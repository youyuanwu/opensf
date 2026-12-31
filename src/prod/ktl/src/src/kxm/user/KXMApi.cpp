/*++

Copyright (c) Microsoft Corporation

Module Name:

    KXMApi.cpp

Abstract:

    Implementation of user space APIs to acces KXM driver.

--*/

#include <cstdint>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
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

import std;
import opensf.os.error;

#define Message(a, b...) //printf("[%s@%d] "a"\n", __FUNCTION__, __LINE__, ##b)

static const char *KXMDeviceName = "/dev/sfkxm";

//////////////////////////////////////
//////////////////////////////////////
////////////KXM Dev APIs/////////////
//////////////////////////////////////
//////////////////////////////////////
KXMHandle KXMOpenDev(void)
{
    int devFD;
    devFD = open(KXMDeviceName, O_RDWR|O_CLOEXEC);
    if(devFD < 0)
        return KXM_USER_EMULATION_FD;
    return (KXMHandle)(long)devFD;
}

ktl::StatusCode KXMCloseDev(KXMHandle DevFD)
{
    int ret;
    
    if(DevFD == KXM_USER_EMULATION_FD)
        return ktl::status::success;

    ret = close((int)(long)DevFD);
    if(ret != 0)
        return LinuxError::LinuxErrorToNTStatus(errno);
    return ktl::status::success;
}

namespace
{
    std::mutex deviceLock;
    KXMHandle sharedDevice = KXM_INVALID_HANDLE_VALUE;
    size_t deviceUsers = 0;

    // Only the legacy BOOL/HANDLE APIs publish an SF error for the caller.
    bool Report(std::error_code error)
    {
        if (!error) { return true; }
        auto code = error.category() == std::generic_category()
            ? LinuxError::LinuxErrorToWinError(error.value())
            : static_cast<std::uint32_t>(error.value());
        opensf::os::set_last_error(code);
        return false;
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
        sharedDevice = KXM_INVALID_HANDLE_VALUE;
    }
    KInvariant(KXMCloseDev(handle_) == ktl::status::success);
}


//////////////////////////////////////
//////////////////////////////////////
////////CompletionPort APIs///////////
//////////////////////////////////////
//////////////////////////////////////

KXMHandle KXMCreateIoCompletionPort(KXMHandle DevFD, KXMHandle FileHandle,
                        KXMHandle CompHandle, std::uintptr_t CompletionKey,
                        std::uint32_t MaxConcurrentThreads)
{
    KXMFileHandle::SPtr handle;
    if (FileHandle != KXM_INVALID_HANDLE_VALUE) { handle = ResolveFile(FileHandle); }
    if (handle && handle->GetCompletionPort())
    {
        opensf::os::set_last_error(WinError::already_assigned);
        return nullptr;
    }
    if (DevFD == KXM_USER_EMULATION_FD && !CompHandle)
    {
        auto& allocator = KtlSystemCoreImp::TryGetDefaultKtlSystemCore()->NonPagedAllocator();
        CompHandle = _new('pcoI', allocator) ktl::UserCompletionQueue();
        if (!CompHandle)
        {
            opensf::os::set_last_error(WinError::not_enough_memory);
            return nullptr;
        }
    }
    else if (DevFD != KXM_USER_EMULATION_FD && (!CompHandle || !handle || !handle->UseFileSystemOnly()))
    {
        // Only event files have driver descriptors. Filesystem completions post to the port directly.
        auto event = handle && !handle->UseFileSystemOnly() ? handle->GetKxmHandle() : KXM_INVALID_HANDLE_VALUE;
        auto port = CreateIoCompletionPortK(DevFD, event, CompHandle, CompletionKey, MaxConcurrentThreads);
        if (!port)
        {
            Report(port.error());
            return nullptr;
        }
        CompHandle = *port;
    }
    if (!handle) { return CompHandle; }
    if (!CompHandle || CompHandle == KXM_INVALID_HANDLE_VALUE)
    {
        opensf::os::set_last_error(WinError::invalid_handle);
        return nullptr;
    }
    if (handle->SetCompletionPort(CompHandle))
    {
        opensf::os::set_last_error(WinError::already_assigned);
        return nullptr;
    }
    handle->SetCompletionKey(CompletionKey);
    handle->SetMaxConcurrentThreads(MaxConcurrentThreads);
    return CompHandle;
}


std::expected<ktl::IoCompletion, std::error_code> ktl::kxm::Take(KXMHandle device, KXMHandle port, std::uint32_t timeout)
{
    if (device == KXM_USER_EMULATION_FD)
    {
        auto& queue = *static_cast<UserCompletionQueue*>(port);
        return std::get<IoCompletion>(queue.Take());
    }
    auto event = GetQueuedCompletionStatusK(device, port, timeout);
    if (!event) { return std::unexpected(event.error()); }
    IoCompletion io{event->CompletionKey, event->Overlapped, event->DataXfred};
    if (event->Status != ktl::status::success) { io.Error = WinError::io_device; }
    return io;
}

std::error_code ktl::kxm::Post(KXMHandle device, KXMHandle port, std::uint32_t bytes, std::uintptr_t key, OVERLAPPED* request)
{
    if (device == KXM_USER_EMULATION_FD)
    {
        auto& queue = *static_cast<UserCompletionQueue*>(port);
        if (!queue.Post(IoCompletion{key, request, bytes})) { return std::make_error_code(std::errc::not_enough_memory); }
        return {};
    }
    return PostQueuedCompletionStatusK(device, port, bytes, key, request);
}

int KXMGetQueuedCompletionStatus(KXMHandle DevFD, KXMHandle CompHandle,
                        std::uint32_t* DataXfred,
                        std::uintptr_t* CompletionKey,
                        OVERLAPPED** Poverlapped, std::uint32_t MilliSecondsTimeout)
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
    return io->Error == 0;
}

int KXMPostQueuedCompletionStatus(KXMHandle DevFD, KXMHandle CompHandle,
                        std::uint32_t DataXfred, std::uintptr_t CompletionKey,
                        OVERLAPPED* Overlapped)
{
    return Report(ktl::kxm::Post(DevFD, CompHandle, DataXfred, CompletionKey, Overlapped));
}

int KXMRegisterCompletionThread(KXMHandle DevFD, KXMHandle CompHandle)
{
    return DevFD == KXM_USER_EMULATION_FD || Report(SetCompletionThreadK(DevFD, CompHandle, RegisterThread));
}

int KXMUnregisterCompletionThread(KXMHandle DevFD, KXMHandle CompHandle)
{
    return DevFD == KXM_USER_EMULATION_FD || Report(SetCompletionThreadK(DevFD, CompHandle, UnregisterThread));
}

int KXMCloseIoCompletionPort(KXMHandle DevFD, KXMHandle CompHandle)
{
    if (DevFD == KXM_USER_EMULATION_FD)
    {
        _delete(static_cast<ktl::UserCompletionQueue*>(CompHandle));
        return true;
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
    _KxmHandle = NULL;
    _CompletionPort = NULL;
    _CompletionKey = 0;
    _MaxConcurrentThreads = 0;
}

KXMFileHandle::~KXMFileHandle()
{
    if (_OwnedPortDevice && _CompletionPort)
    {
        KInvariant(KXMCloseIoCompletionPort(_OwnedPortDevice->Get(), _CompletionPort));
    }
}

bool KXMFileHandle::CreateCompletionPort(std::uint32_t workers)
{
    // The borrowed block-file token owns its port. Pending requests retain
    // both through their reference to the handle, even after the file closes.
    _OwnedPortDevice.emplace();
    return KXMCreateIoCompletionPort(_OwnedPortDevice->Get(), this, nullptr,
        reinterpret_cast<std::uintptr_t>(this), workers) != nullptr;
}

KXMFileHandle::SPtr KXMFileHandle::Create()
{
    return _new(KXM_FILEHANDLE_TAG, KtlSystemCoreImp::TryGetDefaultKtlSystemCore()->PagedAllocator()) KXMFileHandle();
}

bool KXMFileHandle::Close()
{
    if (!_IsOpen.exchange(false))
    {
        return false;
    }

    //
    // Release refcount taken when Handle was created. Note that this
    // will not be valid after the call to Release().
    //
    Release();
    
    return true;
}

void KXMGetCompletionPortInfo(
    KXMHandle FileHandle,
    KXMHandle& CompletionPort,
    std::uintptr_t& CompletionKey,
    std::uint32_t& MaxConcurrentThreads
    )
{
    auto handle = ResolveFile(FileHandle);
    CompletionPort = handle->GetCompletionPort();
    CompletionKey = handle->GetCompletionKey();
    MaxConcurrentThreads = handle->GetMaxConcurrentThreads();
}

KXMHandle KXMCreateFile(
    KXMHandle DevFD,
    int FileFD,
    const char *FileName,
    unsigned long *,
    std::uint8_t IsEventFile,
    FileMode Mode,
    pid_t RemotePID,
    std::uint32_t& Flags
    )
{
    if ((Flags & KXMFLAG_AVOID_FILESYSTEM) && !(Flags & KXMFLAG_USE_FILESYSTEM_ONLY))
    {
        opensf::os::set_last_error(WinError::not_supported);
        return KXM_INVALID_HANDLE_VALUE;
    }
    if (DevFD == KXM_INVALID_HANDLE_VALUE)
    {
        opensf::os::set_last_error(WinError::invalid_handle);
        return KXM_INVALID_HANDLE_VALUE;
    }
    auto handle = KXMFileHandle::Create();
    if (! handle)
    {
        opensf::os::set_last_error(WinError::not_enough_memory);
        return(KXM_INVALID_HANDLE_VALUE);
    }
    
    if (IsEventFile)
    {
        if (DevFD == KXM_USER_EMULATION_FD || (Flags & KXMFLAG_USE_FILESYSTEM_ONLY))
        {
            opensf::os::set_last_error(WinError::not_supported);
            return KXM_INVALID_HANDLE_VALUE;
        }
        auto file = KXMCreateEventFileK(DevFD, FileName, Mode, RemotePID);
        if (!file)
        {
            Report(file.error());
            return KXM_INVALID_HANDLE_VALUE;
        }
        if (*file == KXM_INVALID_HANDLE_VALUE)
        {
            opensf::os::set_last_error(WinError::invalid_handle);
            return KXM_INVALID_HANDLE_VALUE;
        }
        handle->SetKxmHandle(*file);
    }
    else
    {
        if (Mode != BLOCK_FLUSH && Mode != BLOCK_NOFLUSH)
        {
            opensf::os::set_last_error(WinError::invalid_parameter);
            return KXM_INVALID_HANDLE_VALUE;
        }
        auto bound = ktl::AsyncFileBinding::Bind(FileFD);
        if (!bound)
        {
            if (bound.error() == std::errc::not_supported) { opensf::os::set_last_error(WinError::not_supported); }
            else { Report(bound.error()); }
            return KXM_INVALID_HANDLE_VALUE;
        }
        handle->SetFile(*bound);
        Flags |= KXMFLAG_USE_FILESYSTEM_ONLY;
    }
    handle->SetOpen();
    return handle.Detach();
}

ktl::StatusCode KXMReadFileAsync(KXMHandle DevFD, KXMHandle FileHandle, void *UserAddress,
                        int NumPages, OVERLAPPED* Overlapped)
{
    ktl::StatusCode status;
    auto handle = ResolveFile(FileHandle);
    
    if (handle->UseFileSystemOnly())
    {
        status = KXMReadFileAsyncU(DevFD, *handle, UserAddress, NumPages, Overlapped);
    } else {
        status = KXMReadFileAsyncK(DevFD, handle->GetKxmHandle(), UserAddress, NumPages, Overlapped);
    }

    return(status);
}

ktl::StatusCode KXMWriteFileAsync(KXMHandle DevFD, KXMHandle FileHandle, void *UserAddress,
                        int NumPages, OVERLAPPED* Overlapped)
{
    ktl::StatusCode status;
    auto handle = ResolveFile(FileHandle);
    
    if (handle->UseFileSystemOnly())
    {
        status = KXMWriteFileAsyncU(DevFD, *handle, UserAddress, NumPages, Overlapped);
    } else {
        status = KXMWriteFileAsyncK(DevFD, handle->GetKxmHandle(), UserAddress, NumPages, Overlapped);
    }

    return(status);
}

ktl::StatusCode KXMReadFileScatterAsync(KXMHandle DevFD, KXMHandle FileHandle,
                        KXMFileOffset Frag[], int NumEntries, 
                        OVERLAPPED* Overlapped)
{
    ktl::StatusCode status;
    auto handle = ResolveFile(FileHandle);
    
    if (handle->UseFileSystemOnly())
    {
        status = KXMReadFileScatterAsyncU(DevFD, *handle, Frag, NumEntries, Overlapped);
    } else {
        status = KXMReadFileScatterAsyncK(DevFD, handle->GetKxmHandle(), Frag, NumEntries, Overlapped);
    }

    return(status);
}

ktl::StatusCode KXMWriteFileGatherAsync(KXMHandle DevFD, KXMHandle FileHandle,
                        KXMFileOffset Frag[], int NumEntries, 
                        OVERLAPPED* Overlapped)
{
    ktl::StatusCode status;
    auto handle = ResolveFile(FileHandle);
    
    if (handle->UseFileSystemOnly())
    {
        status = KXMWriteFileGatherAsyncU(DevFD, *handle, Frag, NumEntries, Overlapped);
    } else {
        status = KXMWriteFileGatherAsyncK(DevFD, handle->GetKxmHandle(), Frag, NumEntries, Overlapped);
    }

    return(status);
}

ktl::StatusCode KXMFlushBuffersFile(
    KXMHandle DevFD,
    KXMHandle FileHandle
)
{
    auto handle = ResolveFile(FileHandle);
    return handle->UseFileSystemOnly() ? KXMFlushBuffersFileU(DevFD, *handle) : ktl::status::success;
}

ktl::StatusCode KXMCloseFile(KXMHandle DevFD, KXMHandle FileHandle)
{
    auto handle = ResolveFile(FileHandle);
    auto status = handle->UseFileSystemOnly() ? ktl::status::success : KXMCloseFileK(DevFD, handle->GetKxmHandle());
    return handle->Close() ? status : ktl::status::invalid_handle;
}

