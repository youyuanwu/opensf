/*++

Copyright (c) Microsoft Corporation

Module Name:

    KXMApiUser.cpp

Abstract:

    Implementation of user space APIs to acces KXM driver.

--*/

#include "WorkerPool.h"
#include "Common/Global.h"
#include <system_error>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <mntent.h>
#include <errno.h>
#include <ktl.h>
#include <palerr.h>
#include "KXMApi.h"
#include <ktrace.h>

#include "KxmCompletionQueue.h"
#include "KXMUKApi.h"

import opensf.os.error;

#define Message(a, b...) //printf("[%s@%d] "a"\n", __FUNCTION__, __LINE__, ##b)

std::uint32_t pageSize = sysconf(_SC_PAGESIZE);

//////////////////////////////////////
//////////////////////////////////////
////////////KXM File APIs/////////////
//////////////////////////////////////
//////////////////////////////////////

// User

class ReadWriteHelpers
{
    public:
    
    static ssize_t PReadFile(int fd, void* buf, size_t count, off64_t offset)
    {
        ssize_t numRead = 0;
        while (numRead < count) {
            ssize_t num = pread64(fd, buf, count, offset);
            if (num == 0) {
                return numRead;
            }
            if (num < 0 && errno != EINTR) {
                return num;
            }
            numRead += num;
            offset += num;
        }
        return numRead;
    }

    static ssize_t PWriteFile(int fd, const void* buf, size_t count, off64_t offset)
    {
        ssize_t numWrite = 0;
        while (numWrite < count) {
            ssize_t num = pwrite(fd, buf, count, offset);
            if (num == 0) {
                return numWrite;
            }
            else if (num < 0) {
                return num;
            }
            numWrite += num;
            offset += num;
        }
        return numWrite;
    }

    static ssize_t PReadFileV(int fd, struct iovec* iov, int iovcnt, off64_t offset)
    {
        //
        // This routine assumes that a full buffer is read or not read,
        // that is, a partial buffer is never returned
        //
        ssize_t numRead = 0;
        while (iovcnt > 0) {
            ssize_t num = preadv(fd, iov, iovcnt, offset);
            if (num == 0) {
                return numRead;
            }

            if ((num < 0) && (errno != EINTR)) {
                return numRead;
            }

            numRead += num;
            offset += num;

            while ((num > 0) && (iovcnt > 0))
            {
                num -= iov->iov_len;
                iov++;
                iovcnt--;
            }

        }
        return numRead;
    }

    static ssize_t PWriteFileV(int fd, struct iovec* iov, int iovcnt, off64_t offset)
    {
        //
        // This routine assumes that a full buffer is written or not written,
        // that is, a partial buffer is never returned
        //
        ssize_t numRead = 0;
        while (iovcnt > 0) {
            ssize_t num = pwritev(fd, iov, iovcnt, offset);
            if (num == 0) {
                return numRead;
            }

            if ((num < 0) && (errno != EINTR)) {
                return numRead;
            }

            numRead += num;
            offset += num;

            while ((num > 0) && (iovcnt > 0))
            {
                num -= iov->iov_len;
                iov++;
                iovcnt--;
            }

        }
        return numRead;
    }

};

std::expected<int, std::error_code> GetDirectDiskDeviceFD(const char* fileName)
{
    struct stat info;
    if (stat(fileName, &info) != 0) { return std::unexpected(opensf::os::errno_code()); }
    auto device = info.st_dev;
    auto mounts = setmntent("/proc/mounts", "r");
    if (!mounts) { return std::unexpected(opensf::os::errno_code()); }
    KFinally([&] { endmntent(mounts); });
    mntent entry;
    char buffer[4096];
    while (getmntent_r(mounts, &entry, buffer, sizeof(buffer)))
    {
        if (stat(entry.mnt_dir, &info) != 0 || info.st_dev != device || !strstr(entry.mnt_fsname, "/dev/"))
        {
            continue;
        }
        int fd = open(entry.mnt_fsname, O_RDWR | O_SYNC | O_DIRECT | O_CLOEXEC);
        if (fd < 0) { return std::unexpected(opensf::os::errno_code()); }
        return fd;
    }
    return std::unexpected(std::make_error_code(std::errc::no_such_device));
}

class KXMFileOperation : public KShared<KXMFileOperation>
{
    K_FORCE_SHARED(KXMFileOperation);

    public:
        static SPtr Create();
        static NTSTATUS Submit(SPtr operation);

        enum { WriteFileAsync, ReadFileAsync, ReadFileScatterAsync, WriteFileGatherAsync } _Operation;

        HANDLE _DevFD;
        KXMFileHandle::SPtr _FileHandle;
        void* _UserAddress;
        int _NumPages;
        LPOVERLAPPED _Overlapped;
        int _NumEntries;
        struct iovec _Iov[KXM_MAX_FILE_SG];
        KXMFileOffset _Frags[KXM_MAX_FILE_SG];

    private:
        void Execute();
};

KXMFileOperation::KXMFileOperation()
{
}

KXMFileOperation::~KXMFileOperation()
{
}

KXMFileOperation::SPtr KXMFileOperation::Create()
{
    return _new(KXM_FILEHANDLE_TAG,
                KtlSystemCoreImp::TryGetDefaultKtlSystemCore()->PagedAllocator())
            KXMFileOperation();
}

NTSTATUS KXMFileOperation::Submit(SPtr operation)
{
    try
    {
        // Blocking file calls must not compete with the KTL workers that deliver completions.
        constexpr unsigned maxWorkers = 16;
        constexpr unsigned initialWorkers = 4;
        static auto pool = Common::make_global<opensf::worker_pool>(maxWorkers, initialWorkers);
        pool->post([operation = std::move(operation)] { operation->Execute(); });
        return STATUS_PENDING;
    }
    catch (std::bad_alloc const&)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    catch (std::system_error const& error)
    {
        return LinuxError::LinuxErrorToNTStatus(error.code().value());
    }
}

void KXMFileOperation::Execute()
{
    NTSTATUS status;
    ssize_t bytes = 0;
    // A zero-byte transfer must not inherit errno from a previous request.
    errno = 0;
    int fd;
    std::uint64_t offset = (((unsigned long long)_Overlapped->OffsetHigh) << 32) |
                        ((unsigned long long)_Overlapped->Offset & 0xffffffffU);
    
    fd = (int)_FileHandle->GetKxmHandle();
    if (! _FileHandle->IsOpen())
    {
        status = STATUS_INVALID_HANDLE;
        KTraceFailedAsyncRequest(status, NULL, 0, (std::uint64_t)_FileHandle.RawPtr());
    } else {    
        switch(_Operation)
        {
            case KXMFileOperation::WriteFileAsync:
            {
                std::uint32_t length = _NumPages * pageSize;

                bytes = ReadWriteHelpers::PWriteFile(fd, _UserAddress, length, offset);

                if (bytes <= 0)
                {
                    status = LinuxError::LinuxErrorToNTStatus(errno);
                    KDbgCheckpointWDataInformational(0, "KXMFileOperation::WriteFileAsync", status,
                                        (std::uint64_t)_FileHandle.RawPtr(),
                                        (std::uint64_t)_UserAddress,
                                        (std::uint64_t)length,
                                        (std::uint64_t)offset);
                } else {
                    status = STATUS_SUCCESS;
                    _Overlapped->InternalHigh = bytes;
                }

                break;
            }

            case KXMFileOperation::ReadFileAsync:
            {
                std::uint32_t length = _NumPages * pageSize;

                bytes = ReadWriteHelpers::PReadFile(fd, _UserAddress, length, offset);

                if (bytes <= 0)
                {
                    status = LinuxError::LinuxErrorToNTStatus(errno);
                    KDbgCheckpointWDataInformational(0, "KXMFileOperation::ReadFileAsync", status,
                                        (std::uint64_t)_FileHandle.RawPtr(),
                                        (std::uint64_t)_UserAddress,
                                        (std::uint64_t)length,
                                        (std::uint64_t)offset);
                } else {
                    status = STATUS_SUCCESS;
                    _Overlapped->InternalHigh = bytes;
                }

                break;
            }

            case KXMFileOperation::ReadFileScatterAsync:
            {
                std::uint8_t isDirectRead;

                isDirectRead = ! _FileHandle->UseFileSystemOnly();

                if (isDirectRead)
                {
                    status = STATUS_SUCCESS;
                    
                    ssize_t bytes1;
                    
                    bytes = 0;
                    for (std::uint32_t i = 0; i < _NumEntries; i++)
                    {
                        bytes1 = ReadWriteHelpers::PReadFile(fd,
                                                             (void*)_Frags[i].UserAddress,
                                                             _Frags[i].NumPages * pageSize,
                                                             _Frags[i].PhysicalAddress);
                        if (bytes1 <= 0)
                        {
                            status = LinuxError::LinuxErrorToNTStatus(errno);
                            KDbgCheckpointWDataInformational(0, "KXMFileOperation::ReadFileScatterAsync", status,
                                                (std::uint64_t)_FileHandle.RawPtr(),
                                                (std::uint64_t)_Frags[i].UserAddress,
                                                (std::uint64_t)_Frags[i].NumPages * pageSize,
                                                (std::uint64_t)_Frags[i].PhysicalAddress);
                            break;
                        }
                        
                        bytes += bytes1;
                    }
                } else {
                    struct iovec* iov = _Iov;
                    int iovCount = _NumEntries;
                    
                    for (std::uint32_t i = 0; i < iovCount; i++)
                    {
                        iov[i].iov_base = (void *)_Frags[i].UserAddress;
                        iov[i].iov_len = _Frags[i].NumPages * pageSize;
                    }

                    bytes = ReadWriteHelpers::PReadFileV(fd, iov, iovCount, offset);
                    if (bytes <= 0)
                    {
                        status = LinuxError::LinuxErrorToNTStatus(errno);
                        KDbgCheckpointWDataInformational(0, "KXMFileOperation::ReadFileScatterAsync", status,
                                            (std::uint64_t)_FileHandle.RawPtr(),
                                            (std::uint64_t)iov,
                                            (std::uint64_t)iovCount,
                                            (std::uint64_t)offset);
                        
                        for (std::uint32_t i = 0; i < iovCount; i++)
                        {
                            KDbgCheckpointWDataInformational(0, "KXMFileOperation::ReadFileScatterAsync", status,
                                                (std::uint64_t)_FileHandle.RawPtr(),
                                                (std::uint64_t)iov[i].iov_base,
                                                (std::uint64_t)iov[i].iov_len,
                                                (std::uint64_t)0);
                        }
                        
                    } else {
                        status = STATUS_SUCCESS;
                        _Overlapped->InternalHigh = bytes;
                    }
                }
                
                break;
            }

            case KXMFileOperation::WriteFileGatherAsync:
            {
                std::uint8_t isDirectWrite;

                isDirectWrite = ! _FileHandle->UseFileSystemOnly();

                if (isDirectWrite)
                {
                    status = STATUS_SUCCESS;
                    
                    ssize_t bytes1;
                    
                    bytes = 0;
                    for (std::uint32_t i = 0; i < _NumEntries; i++)
                    {
                        bytes1 = ReadWriteHelpers::PWriteFile(fd,
                                                             (void*)_Frags[i].UserAddress,
                                                             _Frags[i].NumPages * pageSize,
                                                             _Frags[i].PhysicalAddress);
                        if (bytes1 <= 0)
                        {
                            status = LinuxError::LinuxErrorToNTStatus(errno);
                            KDbgCheckpointWDataInformational(0, "KXMFileOperation::WriteFileGatherAsync", status,
                                                (std::uint64_t)_FileHandle.RawPtr(),
                                                (std::uint64_t)_Frags[i].UserAddress,
                                                (std::uint64_t)_Frags[i].NumPages * pageSize,
                                                (std::uint64_t)_Frags[i].PhysicalAddress);
                            break;
                        }
                        
                        bytes += bytes1;
                    }
                } else {
                    struct iovec* iov = _Iov;
                    int iovCount = _NumEntries;

                    for (std::uint32_t i = 0; i < iovCount; i++)
                    {
                        iov[i].iov_base = (void *)_Frags[i].UserAddress;
                        iov[i].iov_len = _Frags[i].NumPages * pageSize;
                    }

                    bytes = ReadWriteHelpers::PWriteFileV(fd, iov, iovCount, offset);
                    if (bytes <= 0)
                    {
                        status = LinuxError::LinuxErrorToNTStatus(errno);
                        KDbgCheckpointWDataInformational(0, "KXMFileOperation::WriteFileGatherAsync", status,
                                            (std::uint64_t)_FileHandle.RawPtr(),
                                            (std::uint64_t)iov,
                                            (std::uint64_t)iovCount,
                                            (std::uint64_t)offset);
                        
                        for (std::uint32_t i = 0; i < iovCount; i++)
                        {
                            KDbgCheckpointWDataInformational(0, "KXMFileOperation::WriteFileGatherAsync", status,
                                                (std::uint64_t)_FileHandle.RawPtr(),
                                                (std::uint64_t)iov[i].iov_base,
                                                (std::uint64_t)iov[i].iov_len,
                                                (std::uint64_t)0);
                        }
                    } else {
                        status = STATUS_SUCCESS;
                        _Overlapped->InternalHigh = bytes;
                    }
                }
                break;
            }

            default:
            {
                KInvariant(false);
            }
        }
    }

    //
    // Complete the request back through the completion port
    //
    if (! NT_SUCCESS(status))
    {
        KTraceFailedAsyncRequest(status, NULL, _Operation, (std::uint64_t)_FileHandle.RawPtr());
        KTraceFailedAsyncRequest(status, NULL, errno, (std::uint64_t)_FileHandle.RawPtr());
        KInvariant(status != STATUS_INVALID_PARAMETER);
    }
    
    _Overlapped->Internal = status;
    auto error = ktl::kxm::Post(_DevFD, _FileHandle->GetCompletionPort(), bytes,
                                _FileHandle->GetCompletionKey(), _Overlapped);
    if (error)
    {
        KTraceFailedAsyncRequest(status, nullptr, error.value(), (std::uint64_t)_FileHandle.RawPtr());
        KInvariant(!error);
    }
}

NTSTATUS KXMReadFileAsyncU(HANDLE DevFD, KXMFileHandle& FileHandle, void *UserAddress,
                           int NumPages, LPOVERLAPPED Overlapped)
{
    auto operation = KXMFileOperation::Create();
    if (! operation)
    {
        KTraceFailedAsyncRequest(STATUS_INSUFFICIENT_RESOURCES, NULL, 0, (std::uint64_t)&FileHandle);
        return(STATUS_INSUFFICIENT_RESOURCES);
    }
    
    operation->_Operation = KXMFileOperation::ReadFileAsync;

    operation->_DevFD = DevFD;
    operation->_FileHandle = &FileHandle;
    operation->_UserAddress = UserAddress;
    operation->_NumPages = NumPages;
    operation->_Overlapped = Overlapped;

    return KXMFileOperation::Submit(std::move(operation));
}

NTSTATUS KXMWriteFileAsyncU(HANDLE DevFD, KXMFileHandle& FileHandle, void *UserAddress,
                        int NumPages, LPOVERLAPPED Overlapped)
{
    auto operation = KXMFileOperation::Create();
    if (! operation)
    {
        KTraceFailedAsyncRequest(STATUS_INSUFFICIENT_RESOURCES, NULL, 0, (std::uint64_t)&FileHandle);
        return(STATUS_INSUFFICIENT_RESOURCES);
    }
    
    operation->_Operation = KXMFileOperation::WriteFileAsync;

    operation->_DevFD = DevFD;
    operation->_FileHandle = &FileHandle;
    operation->_UserAddress = UserAddress;
    operation->_NumPages = NumPages;
    operation->_Overlapped = Overlapped;

    return KXMFileOperation::Submit(std::move(operation));
}

NTSTATUS KXMReadFileScatterAsyncU(HANDLE DevFD, KXMFileHandle& FileHandle, 
                        KXMFileOffset Frag[], int NumEntries, 
                        LPOVERLAPPED Overlapped)
{
    auto operation = KXMFileOperation::Create();
    if (! operation)
    {
        KTraceFailedAsyncRequest(STATUS_INSUFFICIENT_RESOURCES, NULL, 0, (std::uint64_t)&FileHandle);
        return(STATUS_INSUFFICIENT_RESOURCES);
    }

    operation->_Operation = KXMFileOperation::ReadFileScatterAsync;

    memcpy(operation->_Frags, Frag, NumEntries * sizeof(KXMFileOffset));
    operation->_DevFD = DevFD;
    operation->_FileHandle = &FileHandle;
    operation->_NumEntries = NumEntries;
    operation->_Overlapped = Overlapped;

    return KXMFileOperation::Submit(std::move(operation));
}

NTSTATUS KXMWriteFileGatherAsyncU(HANDLE DevFD, KXMFileHandle& FileHandle, 
                        KXMFileOffset Frag[], int NumEntries, 
                        LPOVERLAPPED Overlapped)
{
    auto operation = KXMFileOperation::Create();
    if (! operation)
    {
        KTraceFailedAsyncRequest(STATUS_INSUFFICIENT_RESOURCES, NULL, 0, (std::uint64_t)&FileHandle);
        return(STATUS_INSUFFICIENT_RESOURCES);
    }

    operation->_Operation = KXMFileOperation::WriteFileGatherAsync;

    memcpy(operation->_Frags, Frag, NumEntries * sizeof(KXMFileOffset));
    operation->_DevFD = DevFD;
    operation->_FileHandle = &FileHandle;
    operation->_NumEntries = NumEntries;
    operation->_Overlapped = Overlapped;

    return KXMFileOperation::Submit(std::move(operation));
}

NTSTATUS KXMFlushBuffersFileU(HANDLE DevFD, KXMFileHandle& FileHandle)
{
    NTSTATUS status;
    int ret;
    int fd;
    
    //
    // This is assumed to be invoked in a thread that can block
    //
    fd = (int)FileHandle.GetKxmHandle();
    if (! FileHandle.IsOpen())
    {
        status = STATUS_INVALID_HANDLE;
        KTraceFailedAsyncRequest(status, NULL, 0, (std::uint64_t)&FileHandle);
    } else {
        ret = fsync(fd);
        if (ret == -1)
        {
            status = LinuxError::LinuxErrorToNTStatus(errno);
            KTraceFailedAsyncRequest(status, NULL, errno, (std::uint64_t)&FileHandle);
        } else {
            status = STATUS_SUCCESS;
        }
    }
    
    return(status);
}

NTSTATUS KXMCloseFileU(HANDLE DevFD, KXMFileHandle& FileHandle)
{
    NTSTATUS status = STATUS_SUCCESS;

    if (! FileHandle.IsOpen())
    {
        status = STATUS_INVALID_HANDLE;
        KTraceFailedAsyncRequest(status, NULL, 0, (std::uint64_t)&FileHandle);
    } else {
        std::uint8_t isDirectRead;
        isDirectRead = ! FileHandle.UseFileSystemOnly();
        if (isDirectRead)
        {
            int fd = (int)FileHandle.GetKxmHandle();
            close(fd);
        }
    }
    
    return(status);
}
