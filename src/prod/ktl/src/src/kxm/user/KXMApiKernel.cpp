/*++

Copyright (c) Microsoft Corporation

Module Name:

    KXMApiKernel.cpp

Abstract:

    Implementation of user space APIs to access KXM driver.

--*/

#include <cstdint>
#include <algorithm>
#include <cstring>
#include <ktl.h>
#include <palerr.h>
#include <ktrace.h>
#include "KXMKApi.h"

import opensf.os.error;

namespace
{
    int Descriptor(KXMHandle handle)
    {
        return static_cast<int>(reinterpret_cast<std::intptr_t>(handle));
    }

    // A successful ioctl can still report a driver failure in the command.
    template<class Command>
    std::expected<ktl::StatusCode, std::error_code> Invoke(KXMHandle device, unsigned long request, Command& cmd)
    {
        if (::ioctl(Descriptor(device), request, &cmd) < 0)
        {
            auto error = opensf::os::errno_code();
            KTraceFailedAsyncRequest(LinuxError::LinuxErrorToNTStatus(error.value()), nullptr,
                                     error.value(), cmd.Handle);
            return std::unexpected(error);
        }
        if (!ktl::status::succeeded(cmd.Status))
        {
            KTraceFailedAsyncRequest(cmd.Status, nullptr, 0, cmd.Handle);
        }
        return cmd.Status;
    }

    template<class Command>
    std::error_code Check(KXMHandle device, unsigned long request, Command& cmd)
    {
        auto status = Invoke(device, request, cmd);
        if (!status) { return status.error(); }
        if (*status == ktl::status::success) { return {}; }
        return opensf::os::windows_error_code(WinError::NTStatusToWinError(*status));
    }

    ktl::StatusCode FileCommand(KXMHandle device, unsigned long request, auto& cmd)
    {
        auto status = Invoke(device, request, cmd);
        return status ? *status : LinuxError::LinuxErrorToNTStatus(status.error().value());
    }

    std::error_code ExecutePort(KXMHandle device, KXMHandle port, KXMCompletionPortExecute& args)
    {
        KXMExecuteCommand cmd{Descriptor(port), 0, &args};
        return Check(device, KXM_EXECUTE_COMMAND, cmd);
    }
}

std::expected<KXMHandle, std::error_code> CreateIoCompletionPortK(
    KXMHandle device, KXMHandle file, KXMHandle port, std::uintptr_t key, std::uint32_t workers)
{
    if (file == KXM_INVALID_HANDLE_VALUE && port)
    {
        return std::unexpected(opensf::os::windows_error_code(WinError::invalid_handle));
    }

    bool created = !port;
    if (created)
    {
        KXMCompletionPortOpen args{workers};
        KXMOpenCommand cmd{CompletionPort, 0, 0, &args};
        if (auto error = Check(device, KXM_CREATE_DESCRIPTOR, cmd)) { return std::unexpected(error); }
        port = reinterpret_cast<KXMHandle>(static_cast<std::intptr_t>(cmd.Handle));
    }
    if (file != KXM_INVALID_HANDLE_VALUE)
    {
        KXMFileAssociateCmd args{key};
        KXMAssociationCommand cmd{Descriptor(file), Descriptor(port), 0, &args};
        if (auto error = Check(device, KXM_ASSOCIATE_FILE_WITH_COMP_PORT, cmd))
        {
            if (created) { CloseIoCompletionPortK(device, port); }
            return std::unexpected(error);
        }
    }
    return port;
}

std::expected<KXMCompletionEvent, std::error_code> GetQueuedCompletionStatusK(
    KXMHandle device, KXMHandle port, std::uint32_t timeout)
{
    KXMCompletionPortExecute args{GetCompletedEvent, timeout, {}};
    if (auto error = ExecutePort(device, port, args)) { return std::unexpected(error); }
    auto& event = args.CompletionEvent;
    if (event.Overlapped)
    {
        event.Overlapped->Internal = event.Status;
        event.Overlapped->InternalHigh = event.Status == ktl::status::success ? event.DataXfred : 0;
    }
    return event;
}

std::error_code PostQueuedCompletionStatusK(
    KXMHandle device, KXMHandle port, std::uint32_t bytes, std::uintptr_t key, OVERLAPPED* request)
{
    auto status = request ? static_cast<ktl::StatusCode>(request->Internal) : ktl::status::success;
    KXMCompletionPortExecute args{PostCompletionEvent, 0, {status, key, bytes, request}};
    if (request) { request->InternalHigh = bytes; }
    return ExecutePort(device, port, args);
}

std::error_code SetCompletionThreadK(KXMHandle device, KXMHandle port, CPortExecuteCommand command)
{
    KXMCompletionPortExecute args{command, 0, {}};
    return ExecutePort(device, port, args);
}

std::error_code CloseIoCompletionPortK(KXMHandle device, KXMHandle port)
{
    KXMCompletionPortClose args{};
    KXMCloseCommand cmd{Descriptor(port), 0, &args};
    return Check(device, KXM_CLOSE_DESCRIPTOR, cmd);
}

std::expected<KXMHandle, std::error_code> KXMCreateFileK(
    KXMHandle device, const char* name, unsigned long* cacheEntries, bool eventFile,
    FileMode mode, pid_t remotePid, std::uint32_t)
{
    if (!name || strnlen(name, MAX_FILE_NAME_LEN) >= MAX_FILE_NAME_LEN ||
        (eventFile ? mode != EVENT_PRODUCER && mode != EVENT_CONSUMER
                   : mode != BLOCK_FLUSH && mode != BLOCK_NOFLUSH))
    {
        return std::unexpected(opensf::os::windows_error_code(WinError::invalid_parameter));
    }

    KXMFileOpen args{};
    args.Mode = mode;
    std::memcpy(args.FileName, name, std::strlen(name) + 1);
    if (eventFile) { args.RemotePID = remotePid; }
    else if (cacheEntries) { std::copy_n(cacheEntries, NUM_CACHE_LIST_BUCKETS, args.NumCacheEntries); }
    KXMOpenCommand cmd{eventFile ? EventFile : BlockFile, -1, 0, &args};
    if (auto error = Check(device, KXM_CREATE_DESCRIPTOR, cmd)) { return std::unexpected(error); }
    return reinterpret_cast<KXMHandle>(static_cast<std::intptr_t>(cmd.Handle));
}

namespace
{
    ktl::StatusCode Transfer(KXMHandle device, KXMHandle file, FileExecuteCommand command, KXMFileOffset* fragments,
                      int count, OVERLAPPED* request)
    {
        if (!request || count <= 0 || count > KXM_MAX_FILE_SG) { return ktl::status::invalid_parameter; }
        KXMFileExecute args{command, request, count, fragments};
        KXMExecuteCommand cmd{Descriptor(file), 0, &args};
        return FileCommand(device, KXM_EXECUTE_COMMAND, cmd);
    }

    ktl::StatusCode TransferBuffer(KXMHandle device, KXMHandle file, FileExecuteCommand command,
                            void* address, int pages, OVERLAPPED* request)
    {
        if (!request) { return ktl::status::invalid_parameter; }
        auto offset = (static_cast<std::uint64_t>(request->OffsetHigh) << 32) | request->Offset;
        KXMFileOffset fragment{reinterpret_cast<std::uintptr_t>(address), offset, static_cast<std::uint64_t>(pages)};
        return Transfer(device, file, command, &fragment, 1, request);
    }
}

ktl::StatusCode KXMReadFileAsyncK(KXMHandle device, KXMHandle file, void* address, int pages, OVERLAPPED* request)
{
    return TransferBuffer(device, file, ReadKXMFile, address, pages, request);
}

ktl::StatusCode KXMWriteFileAsyncK(KXMHandle device, KXMHandle file, void* address, int pages, OVERLAPPED* request)
{
    return TransferBuffer(device, file, WriteKXMFile, address, pages, request);
}

ktl::StatusCode KXMReadFileScatterAsyncK(KXMHandle device, KXMHandle file, KXMFileOffset fragments[],
                                  int count, OVERLAPPED* request)
{
    auto status = Transfer(device, file, ReadKXMFile, fragments, count, request);
    return status == ktl::status::success ? ktl::status::pending : status;
}

ktl::StatusCode KXMWriteFileGatherAsyncK(KXMHandle device, KXMHandle file, KXMFileOffset fragments[],
                                  int count, OVERLAPPED* request)
{
    auto status = Transfer(device, file, WriteKXMFile, fragments, count, request);
    return status == ktl::status::success ? ktl::status::pending : status;
}

ktl::StatusCode KXMFlushBuffersFileK(KXMHandle, KXMHandle)
{
    // The driver bypasses the filesystem cache and uses FUA for BLOCK_FLUSH.
    return ktl::status::success;
}

ktl::StatusCode KXMCloseFileK(KXMHandle device, KXMHandle file)
{
    KXMFileClose args{};
    KXMCloseCommand cmd{Descriptor(file), 0, &args};
    return FileCommand(device, KXM_CLOSE_DESCRIPTOR, cmd);
}
