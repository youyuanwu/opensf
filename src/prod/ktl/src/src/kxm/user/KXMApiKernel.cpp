/*++

Copyright (c) Microsoft Corporation

Module Name:

    KXMApiKernel.cpp

Abstract:

    Implementation of user space APIs to access KXM driver.

--*/

#include <algorithm>
#include <cstring>
#include <ktl.h>
#include <palerr.h>
#include <ktrace.h>
#include "KXMKApi.h"

import opensf.os.error;

namespace
{
    int Descriptor(HANDLE handle)
    {
        return static_cast<int>(reinterpret_cast<intptr_t>(handle));
    }

    // A successful ioctl can still report a driver failure in the command.
    template<class Command>
    std::expected<NTSTATUS, std::error_code> Invoke(HANDLE device, unsigned long request, Command& cmd)
    {
        if (::ioctl(Descriptor(device), request, &cmd) < 0)
        {
            auto error = opensf::os::errno_code();
            KTraceFailedAsyncRequest(LinuxError::LinuxErrorToNTStatus(error.value()), nullptr,
                                     error.value(), cmd.Handle);
            return std::unexpected(error);
        }
        if (!NT_SUCCESS(cmd.Status))
        {
            KTraceFailedAsyncRequest(cmd.Status, nullptr, 0, cmd.Handle);
        }
        return cmd.Status;
    }

    template<class Command>
    std::error_code Check(HANDLE device, unsigned long request, Command& cmd)
    {
        auto status = Invoke(device, request, cmd);
        if (!status) { return status.error(); }
        if (*status == STATUS_SUCCESS) { return {}; }
        return opensf::os::windows_error_code(WinError::NTStatusToWinError(*status));
    }

    NTSTATUS FileCommand(HANDLE device, unsigned long request, auto& cmd)
    {
        auto status = Invoke(device, request, cmd);
        return status ? *status : LinuxError::LinuxErrorToNTStatus(status.error().value());
    }

    std::error_code ExecutePort(HANDLE device, HANDLE port, KXMCompletionPortExecute& args)
    {
        KXMExecuteCommand cmd{Descriptor(port), 0, &args};
        return Check(device, KXM_EXECUTE_COMMAND, cmd);
    }
}

std::expected<HANDLE, std::error_code> CreateIoCompletionPortK(
    HANDLE device, HANDLE file, HANDLE port, std::uintptr_t key, std::uint32_t workers)
{
    if (file == INVALID_HANDLE_VALUE && port)
    {
        return std::unexpected(opensf::os::windows_error_code(ERROR_INVALID_HANDLE));
    }

    bool created = !port;
    if (created)
    {
        KXMCompletionPortOpen args{workers};
        KXMOpenCommand cmd{CompletionPort, 0, 0, &args};
        if (auto error = Check(device, KXM_CREATE_DESCRIPTOR, cmd)) { return std::unexpected(error); }
        port = reinterpret_cast<HANDLE>(static_cast<intptr_t>(cmd.Handle));
    }
    if (file != INVALID_HANDLE_VALUE)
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
    HANDLE device, HANDLE port, std::uint32_t timeout)
{
    KXMCompletionPortExecute args{GetCompletedEvent, timeout, {}};
    if (auto error = ExecutePort(device, port, args)) { return std::unexpected(error); }
    auto& event = args.CompletionEvent;
    if (event.Overlapped)
    {
        event.Overlapped->Internal = event.Status;
        event.Overlapped->InternalHigh = event.Status == STATUS_SUCCESS ? event.DataXfred : 0;
    }
    return event;
}

std::error_code PostQueuedCompletionStatusK(
    HANDLE device, HANDLE port, std::uint32_t bytes, std::uintptr_t key, OVERLAPPED* request)
{
    auto status = request ? static_cast<NTSTATUS>(request->Internal) : STATUS_SUCCESS;
    KXMCompletionPortExecute args{PostCompletionEvent, 0, {status, key, bytes, request}};
    if (request) { request->InternalHigh = bytes; }
    return ExecutePort(device, port, args);
}

std::error_code SetCompletionThreadK(HANDLE device, HANDLE port, CPortExecuteCommand command)
{
    KXMCompletionPortExecute args{command, 0, {}};
    return ExecutePort(device, port, args);
}

std::error_code CloseIoCompletionPortK(HANDLE device, HANDLE port)
{
    KXMCompletionPortClose args{};
    KXMCloseCommand cmd{Descriptor(port), 0, &args};
    return Check(device, KXM_CLOSE_DESCRIPTOR, cmd);
}

std::expected<HANDLE, std::error_code> KXMCreateFileK(
    HANDLE device, const char* name, unsigned long* cacheEntries, std::uint8_t eventFile,
    FileMode mode, pid_t remotePid, std::uint32_t)
{
    if (!name || strnlen(name, MAX_FILE_NAME_LEN) >= MAX_FILE_NAME_LEN ||
        (eventFile ? mode != EVENT_PRODUCER && mode != EVENT_CONSUMER
                   : mode != BLOCK_FLUSH && mode != BLOCK_NOFLUSH))
    {
        return std::unexpected(opensf::os::windows_error_code(ERROR_INVALID_PARAMETER));
    }

    KXMFileOpen args{};
    args.Mode = mode;
    std::memcpy(args.FileName, name, std::strlen(name) + 1);
    if (eventFile) { args.RemotePID = remotePid; }
    else if (cacheEntries) { std::copy_n(cacheEntries, NUM_CACHE_LIST_BUCKETS, args.NumCacheEntries); }
    KXMOpenCommand cmd{eventFile ? EventFile : BlockFile, -1, 0, &args};
    if (auto error = Check(device, KXM_CREATE_DESCRIPTOR, cmd)) { return std::unexpected(error); }
    return reinterpret_cast<HANDLE>(static_cast<intptr_t>(cmd.Handle));
}

namespace
{
    NTSTATUS Transfer(HANDLE device, HANDLE file, FileExecuteCommand command, KXMFileOffset* fragments,
                      int count, OVERLAPPED* request)
    {
        if (!request || count <= 0 || count > KXM_MAX_FILE_SG) { return STATUS_INVALID_PARAMETER; }
        KXMFileExecute args{command, request, count, fragments};
        KXMExecuteCommand cmd{Descriptor(file), 0, &args};
        return FileCommand(device, KXM_EXECUTE_COMMAND, cmd);
    }

    NTSTATUS TransferBuffer(HANDLE device, HANDLE file, FileExecuteCommand command,
                            void* address, int pages, OVERLAPPED* request)
    {
        if (!request) { return STATUS_INVALID_PARAMETER; }
        auto offset = (static_cast<std::uint64_t>(request->OffsetHigh) << 32) | request->Offset;
        KXMFileOffset fragment{reinterpret_cast<uintptr_t>(address), offset, static_cast<std::uint64_t>(pages)};
        return Transfer(device, file, command, &fragment, 1, request);
    }
}

NTSTATUS KXMReadFileAsyncK(HANDLE device, HANDLE file, void* address, int pages, OVERLAPPED* request)
{
    return TransferBuffer(device, file, ReadKXMFile, address, pages, request);
}

NTSTATUS KXMWriteFileAsyncK(HANDLE device, HANDLE file, void* address, int pages, OVERLAPPED* request)
{
    return TransferBuffer(device, file, WriteKXMFile, address, pages, request);
}

NTSTATUS KXMReadFileScatterAsyncK(HANDLE device, HANDLE file, KXMFileOffset fragments[],
                                  int count, OVERLAPPED* request)
{
    auto status = Transfer(device, file, ReadKXMFile, fragments, count, request);
    return status == STATUS_SUCCESS ? STATUS_PENDING : status;
}

NTSTATUS KXMWriteFileGatherAsyncK(HANDLE device, HANDLE file, KXMFileOffset fragments[],
                                  int count, OVERLAPPED* request)
{
    auto status = Transfer(device, file, WriteKXMFile, fragments, count, request);
    return status == STATUS_SUCCESS ? STATUS_PENDING : status;
}

NTSTATUS KXMFlushBuffersFileK(HANDLE, HANDLE)
{
    // The driver bypasses the filesystem cache and uses FUA for BLOCK_FLUSH.
    return STATUS_SUCCESS;
}

NTSTATUS KXMCloseFileK(HANDLE device, HANDLE file)
{
    KXMFileClose args{};
    KXMCloseCommand cmd{Descriptor(file), 0, &args};
    return FileCommand(device, KXM_CLOSE_DESCRIPTOR, cmd);
}
