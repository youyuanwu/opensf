/*++

Copyright (c) Microsoft Corporation

Module Name:

    KXMApi.cpp

Abstract:

    Implementation of user space APIs to acces KXM driver.

--*/

#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <ktl.h>
#include <palerr.h>
#include "KXMApi.h"
#include <ktrace.h>

#include "KxmDevice.h"
#include "KxmCompletionQueue.h"
#include "KXMUKApi.h"

import opensf.os.error;

#define Message(a, b...) //printf("[%s@%d] "a"\n", __FUNCTION__, __LINE__, ##b)

static const char *KXMDeviceName = "/dev/sfkxm";

//////////////////////////////////////
//////////////////////////////////////
////////////KXM Dev APIs/////////////
//////////////////////////////////////
//////////////////////////////////////
HANDLE KXMOpenDev(void)
{
    int devFD;
    devFD = open(KXMDeviceName, O_RDWR|O_CLOEXEC);
    if(devFD < 0)
        return KXM_USER_EMULATION_FD;
    return (HANDLE)(long)devFD; 
}

NTSTATUS KXMCloseDev(HANDLE DevFD)
{
    int ret;
    
    if(DevFD == KXM_USER_EMULATION_FD)
        return STATUS_SUCCESS;

    ret = close((int)(long)DevFD);
    if(ret != 0)
        return LinuxError::LinuxErrorToNTStatus(errno);
    return STATUS_SUCCESS;
}

namespace
{
    KSpinLock deviceLock;
    HANDLE sharedDevice = INVALID_HANDLE_VALUE;
    size_t deviceUsers = 0;

    KXMFileHandle::SPtr ResolveFile(HANDLE file)
    {
        auto handle = static_cast<KXMFileHandle*>(file);
        KInvariant(is_type<KXMFileHandle>(handle));
        return handle;
    }

    // Only the legacy BOOL/HANDLE APIs publish an SF error for the caller.
    BOOL Report(std::error_code error)
    {
        if (!error) { return TRUE; }
        auto code = error.category() == std::generic_category()
            ? LinuxError::LinuxErrorToWinError(error.value())
            : static_cast<DWORD>(error.value());
        opensf::os::set_last_error(code);
        return FALSE;
    }
}

ktl::KxmDevice::KxmDevice()
{
    K_LOCK_BLOCK(deviceLock)
    {
        if (deviceUsers++ == 0) { sharedDevice = KXMOpenDev(); }
        handle_ = sharedDevice;
    }
}

ktl::KxmDevice::~KxmDevice()
{
    K_LOCK_BLOCK(deviceLock)
    {
        if (--deviceUsers != 0) { return; }
        sharedDevice = INVALID_HANDLE_VALUE;
    }
    KInvariant(KXMCloseDev(handle_) == STATUS_SUCCESS);
}


//////////////////////////////////////
//////////////////////////////////////
////////CompletionPort APIs///////////
//////////////////////////////////////
//////////////////////////////////////

HANDLE KXMCreateIoCompletionPort(HANDLE DevFD, HANDLE FileHandle, 
                        HANDLE CompHandle, ULONG_PTR CompletionKey, 
                        DWORD MaxConcurrentThreads)
{
    if (DevFD == KXM_USER_EMULATION_FD && FileHandle == INVALID_HANDLE_VALUE)
    {
        if (CompHandle) { return CompHandle; }
        auto& allocator = KtlSystemCoreImp::TryGetDefaultKtlSystemCore()->NonPagedAllocator();
        auto queue = _new('pcoI', allocator) ktl::UserCompletionQueue();
        if (!queue) { opensf::os::set_last_error(ERROR_NOT_ENOUGH_MEMORY); }
        return queue;
    }

    KXMFileHandle::SPtr handle;
    if (FileHandle != INVALID_HANDLE_VALUE) { handle = ResolveFile(FileHandle); }
    if (DevFD != KXM_USER_EMULATION_FD && (!handle || !handle->UseFileSystemOnly()))
    {
        auto port = CreateIoCompletionPortK(DevFD, handle ? handle->GetKxmHandle() : INVALID_HANDLE_VALUE,
                                            CompHandle, CompletionKey, MaxConcurrentThreads);
        if (!port)
        {
            Report(port.error());
            return nullptr;
        }
        CompHandle = *port;
    }
    if (!handle) { return CompHandle; }
    if (!CompHandle || CompHandle == INVALID_HANDLE_VALUE)
    {
        opensf::os::set_last_error(ERROR_INVALID_HANDLE);
        return nullptr;
    }
    if (handle->SetCompletionPort(CompHandle))
    {
        opensf::os::set_last_error(ERROR_ALREADY_ASSIGNED);
        return nullptr;
    }
    handle->SetCompletionKey(CompletionKey);
    handle->SetMaxConcurrentThreads(MaxConcurrentThreads);
    return CompHandle;
}


std::expected<ktl::IoCompletion, std::error_code> ktl::kxm::Take(HANDLE device, HANDLE port, DWORD timeout)
{
    if (device == KXM_USER_EMULATION_FD)
    {
        auto& queue = *static_cast<UserCompletionQueue*>(port);
        return std::get<IoCompletion>(queue.Take());
    }
    auto event = GetQueuedCompletionStatusK(device, port, timeout);
    if (!event) { return std::unexpected(event.error()); }
    IoCompletion io{event->CompletionKey, event->Overlapped, event->DataXfred};
    if (event->Status != STATUS_SUCCESS) { io.Error = ERROR_IO_DEVICE; }
    return io;
}

std::error_code ktl::kxm::Post(HANDLE device, HANDLE port, DWORD bytes, ULONG_PTR key, OVERLAPPED* request)
{
    if (device == KXM_USER_EMULATION_FD)
    {
        auto& queue = *static_cast<UserCompletionQueue*>(port);
        if (!queue.Post(IoCompletion{key, request, bytes})) { return std::make_error_code(std::errc::not_enough_memory); }
        return {};
    }
    return PostQueuedCompletionStatusK(device, port, bytes, key, request);
}

BOOL KXMGetQueuedCompletionStatus(HANDLE DevFD, HANDLE CompHandle,
                        LPDWORD DataXfred,
                        PULONG_PTR CompletionKey, 
                        LPOVERLAPPED *Poverlapped, DWORD MilliSecondsTimeout)
{
    auto io = ktl::kxm::Take(DevFD, CompHandle, MilliSecondsTimeout);
    if (!io)
    {
        *Poverlapped = nullptr;
        return Report(io.error());
    }
    *DataXfred = io->Bytes;
    *CompletionKey = io->Key;
    *Poverlapped = io->Request;
    if (io->Error) { opensf::os::set_last_error(io->Error); }
    return io->Error == NO_ERROR;
}

BOOL KXMPostQueuedCompletionStatus(HANDLE DevFD, HANDLE CompHandle, 
                        DWORD DataXfred, ULONG_PTR CompletionKey, 
                        LPOVERLAPPED Overlapped)
{
    return Report(ktl::kxm::Post(DevFD, CompHandle, DataXfred, CompletionKey, Overlapped));
}

BOOL KXMRegisterCompletionThread(HANDLE DevFD, HANDLE CompHandle)
{
    return DevFD == KXM_USER_EMULATION_FD || Report(SetCompletionThreadK(DevFD, CompHandle, RegisterThread));
}

BOOL KXMUnregisterCompletionThread(HANDLE DevFD, HANDLE CompHandle)
{
    return DevFD == KXM_USER_EMULATION_FD || Report(SetCompletionThreadK(DevFD, CompHandle, UnregisterThread));
}

BOOL KXMCloseIoCompletionPort(HANDLE DevFD, HANDLE CompHandle)
{
    if (DevFD == KXM_USER_EMULATION_FD)
    {
        _delete(static_cast<ktl::UserCompletionQueue*>(CompHandle));
        return TRUE;
    }
    return Report(CloseIoCompletionPortK(DevFD, CompHandle));
}


//////////////////////////////////////
//////////////////////////////////////
////////////KXM File APIs/////////////
//////////////////////////////////////
//////////////////////////////////////

KXMFileHandle::KXMFileHandle()
{
    _IsOpen = 0;
    _UseFileSystemOnly = FALSE;
    _KxmHandle = NULL;
    _CompletionPort = NULL;
    _CompletionKey = 0;
}

KXMFileHandle::~KXMFileHandle()
{
}


KXMFileHandle::SPtr KXMFileHandle::Create()
{
    return _new(KXM_FILEHANDLE_TAG, KtlSystemCoreImp::TryGetDefaultKtlSystemCore()->PagedAllocator()) KXMFileHandle();
}

BOOL KXMFileHandle::Close()
{
    LONG wasOpen;

    wasOpen = InterlockedCompareExchange(&_IsOpen, 0, 1);
    if (wasOpen == 0)
    {
        return FALSE;
    }

    //
    // Release refcount taken when Handle was created. Note that this
    // will not be valid after the call to Release().
    //
    Release();
    
    return TRUE;
}

VOID KXMGetCompletionPortInfo(
    HANDLE FileHandle,
    HANDLE& CompletionPort,
    ULONG_PTR& CompletionKey,
    ULONG& MaxConcurrentThreads
    )
{
    auto handle = ResolveFile(FileHandle);
    CompletionPort = handle->GetCompletionPort();
    CompletionKey = handle->GetCompletionKey();
    MaxConcurrentThreads = handle->GetMaxConcurrentThreads();
}

HANDLE KXMCreateFile(
    HANDLE DevFD,
    int FileFD,
    const char *FileName,
    unsigned long *NumCacheEntries,
    BOOLEAN IsEventFile,
    FileMode Mode,
    pid_t RemotePID,
    ULONG& Flags
    )
{
    auto handle = KXMFileHandle::Create();
    if (! handle)
    {
        opensf::os::set_last_error(ERROR_NOT_ENOUGH_MEMORY);
        return(INVALID_HANDLE_VALUE);
    }
    
    HANDLE kxmHandle = INVALID_HANDLE_VALUE;
    if (!(Flags & KXMFLAG_USE_FILESYSTEM_ONLY) && DevFD != KXM_USER_EMULATION_FD)
    {
        auto file = KXMCreateFileK(DevFD, FileName, NumCacheEntries, IsEventFile, Mode, RemotePID, Flags);
        if (!file)
        {
            Report(file.error());
            return INVALID_HANDLE_VALUE;
        }
        kxmHandle = *file;
    }
    else
    {
        if (IsEventFile)
        {
            opensf::os::set_last_error(ERROR_NOT_SUPPORTED);
            return INVALID_HANDLE_VALUE;
        }
        if (!(Flags & KXMFLAG_USE_FILESYSTEM_ONLY))
        {
            auto direct = GetDirectDiskDeviceFD(FileName);
            if (direct) { kxmHandle = reinterpret_cast<HANDLE>(static_cast<intptr_t>(*direct)); }
            else { Flags |= KXMFLAG_USE_FILESYSTEM_ONLY; }
        }
        if (Flags & KXMFLAG_USE_FILESYSTEM_ONLY)
        {
            // The upper layer owns the descriptor, including after direct I/O fallback.
            handle->SetUseFileSystemOnly();
            kxmHandle = reinterpret_cast<HANDLE>(static_cast<intptr_t>(FileFD));
        }
    }
    if (kxmHandle == INVALID_HANDLE_VALUE)
    {
        opensf::os::set_last_error(ERROR_INVALID_HANDLE);
        return INVALID_HANDLE_VALUE;
    }
    handle->SetKxmHandle(kxmHandle);
    handle->SetOpen();
    return handle.Detach();
}

NTSTATUS KXMReadFileAsync(HANDLE DevFD, HANDLE FileHandle, void *UserAddress,
                        int NumPages, LPOVERLAPPED Overlapped)
{
    NTSTATUS status;
    auto handle = ResolveFile(FileHandle);
    
    if ((handle->UseFileSystemOnly()) || (DevFD == KXM_USER_EMULATION_FD))
    {
        status = KXMReadFileAsyncU(DevFD, *handle, UserAddress, NumPages, Overlapped);
    } else {
        status = KXMReadFileAsyncK(DevFD, handle->GetKxmHandle(), UserAddress, NumPages, Overlapped);
    }

    return(status);
}

NTSTATUS KXMWriteFileAsync(HANDLE DevFD, HANDLE FileHandle, void *UserAddress,
                        int NumPages, LPOVERLAPPED Overlapped)
{
    NTSTATUS status;
    auto handle = ResolveFile(FileHandle);
    
    if ((handle->UseFileSystemOnly()) || (DevFD == KXM_USER_EMULATION_FD))
    {
        status = KXMWriteFileAsyncU(DevFD, *handle, UserAddress, NumPages, Overlapped);
    } else {
        status = KXMWriteFileAsyncK(DevFD, handle->GetKxmHandle(), UserAddress, NumPages, Overlapped);
    }

    return(status);
}

NTSTATUS KXMReadFileScatterAsync(HANDLE DevFD, HANDLE FileHandle, 
                        KXMFileOffset Frag[], int NumEntries, 
                        LPOVERLAPPED Overlapped)
{
    NTSTATUS status;
    auto handle = ResolveFile(FileHandle);
    
    if ((handle->UseFileSystemOnly()) || (DevFD == KXM_USER_EMULATION_FD))
    {
        status = KXMReadFileScatterAsyncU(DevFD, *handle, Frag, NumEntries, Overlapped);
    } else {
        status = KXMReadFileScatterAsyncK(DevFD, handle->GetKxmHandle(), Frag, NumEntries, Overlapped);
    }

    return(status);
}

NTSTATUS KXMWriteFileGatherAsync(HANDLE DevFD, HANDLE FileHandle, 
                        KXMFileOffset Frag[], int NumEntries, 
                        LPOVERLAPPED Overlapped)
{
    NTSTATUS status;
    auto handle = ResolveFile(FileHandle);
    
    if ((handle->UseFileSystemOnly()) || (DevFD == KXM_USER_EMULATION_FD))
    {
        status = KXMWriteFileGatherAsyncU(DevFD, *handle, Frag, NumEntries, Overlapped);
    } else {
        status = KXMWriteFileGatherAsyncK(DevFD, handle->GetKxmHandle(), Frag, NumEntries, Overlapped);
    }

    return(status);
}

NTSTATUS KXMFlushBuffersFile(
    HANDLE DevFD,                            
    HANDLE FileHandle
)
{
    NTSTATUS status;
    auto handle = ResolveFile(FileHandle);
    
    if ((handle->UseFileSystemOnly()) || (DevFD == KXM_USER_EMULATION_FD))
    {
        status = KXMFlushBuffersFileU(DevFD, *handle);
    } else {
        status = KXMFlushBuffersFileK(DevFD, handle->GetKxmHandle());
    }

    return(status);
}

NTSTATUS KXMCloseFile(HANDLE DevFD, HANDLE FileHandle)
{
    NTSTATUS status;
    auto handle = ResolveFile(FileHandle);
    
    if ((handle->UseFileSystemOnly()) || (DevFD == KXM_USER_EMULATION_FD))
    {
        status = KXMCloseFileU(DevFD, *handle);
    } else {
        status = KXMCloseFileK(DevFD, handle->GetKxmHandle());
    }

    return handle->Close() ? status : STATUS_INVALID_HANDLE;
}

