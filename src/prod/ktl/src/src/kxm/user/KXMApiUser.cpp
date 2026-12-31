// Copyright (c) Microsoft Corporation. All rights reserved.

#include "Common/Global.h"
#include <unistd.h>
#include <ktl.h>
#include <palerr.h>
#include <ktrace.h>
#include "KxmCompletionQueue.h"
#include "KxmFile.h"
#include "KXMUKApi.h"

import std;
import opensf.os.system;

std::expected<int, std::error_code> KXMFileHandle::BindFile(int fd)
try
{
    static auto service = Common::make_global<opensf::os::async_file_service>();
    // Queued operations must survive reuse of LinuxBlockFile's descriptor.
    auto copy = opensf::os::file::borrow(fd).duplicate_handle();
    if (!copy) { return std::unexpected(copy.error()); }
    KFinally([&] { if (!_File) { close(static_cast<int>(*copy)); } });
    auto bound = service->adopt(*copy);
    if (!bound) { return std::unexpected(bound.error()); }
    _File = std::move(*bound);
    return static_cast<int>(*copy);
}
catch (std::bad_alloc const&) { return std::unexpected(std::make_error_code(std::errc::not_enough_memory)); }
catch (std::system_error const& error) { return std::unexpected(error.code()); }

namespace
{
    const auto pageSize = opensf::os::page_size();

    template<class Byte>
    ktl::StatusCode Submit(KXMHandle device, KXMFileHandle& file, const KXMFileOffset* fragments,
                           int count, OVERLAPPED* request)
    try
    {
        if (!request || !fragments || count <= 0 || count > KXM_MAX_FILE_SG) { return ktl::status::invalid_parameter; }
        if (!file.IsOpen()) { return ktl::status::invalid_handle; }
        std::span<Byte> buffers[KXM_MAX_FILE_SG];
        // Completion byte counts are 32-bit.
        std::uint32_t total = 0;
        for (int i = 0; i < count; ++i)
        {
            auto const& fragment = fragments[i];
            if (!fragment.NumPages || fragment.NumPages > (UINT32_MAX - total) / pageSize)
            {
                return ktl::status::invalid_parameter;
            }
            auto length = static_cast<std::uint32_t>(fragment.NumPages * pageSize);
            buffers[i] = {reinterpret_cast<Byte*>(fragment.UserAddress), length};
            total += length;
        }
        auto done = [device, owner = KXMFileHandle::SPtr(&file), request](std::error_code error, std::size_t bytes) {
            // KXM reports EOF before any data as failure, and no partial count on error.
            auto status = error ? LinuxError::LinuxErrorToNTStatus(error.value())
                                : bytes ? ktl::status::success : ktl::status::internal_error;
            if (!ktl::status::succeeded(status))
            {
                KTraceFailedAsyncRequest(status, nullptr, std::is_const_v<Byte>,
                                         reinterpret_cast<std::uintptr_t>(owner.RawPtr()));
            }
            auto transferred = error ? 0u : static_cast<std::uint32_t>(bytes);
            request->Internal = status;
            request->InternalHigh = transferred;
            auto posted = ktl::kxm::Post(device, owner->GetCompletionPort(), transferred, owner->GetCompletionKey(), request);
            if (posted)
            {
                KTraceFailedAsyncRequest(status, nullptr, posted.value(), reinterpret_cast<std::uintptr_t>(owner.RawPtr()));
                KInvariant(!posted);
            }
        };
        auto offset = (static_cast<std::uint64_t>(request->OffsetHigh) << 32) | request->Offset;
        auto sequence = std::span(buffers, static_cast<std::size_t>(count));
        if constexpr (std::is_const_v<Byte>) { file.GetFile().async_write_at(offset, sequence, std::move(done)); }
        else { file.GetFile().async_read_at(offset, sequence, std::move(done)); }
        return ktl::status::pending;
    }
    catch (std::bad_alloc const&) { return ktl::status::insufficient_resources; }
    catch (std::system_error const& error) { return LinuxError::LinuxErrorToNTStatus(error.code().value()); }

    template<class Byte>
    ktl::StatusCode SubmitBuffer(KXMHandle device, KXMFileHandle& file, void* address, int pages, OVERLAPPED* request)
    {
        if (pages <= 0) { return ktl::status::invalid_parameter; }
        KXMFileOffset fragment{reinterpret_cast<std::uintptr_t>(address), 0, static_cast<std::uint64_t>(pages)};
        return Submit<Byte>(device, file, &fragment, 1, request);
    }
}

ktl::StatusCode KXMReadFileAsyncU(KXMHandle device, KXMFileHandle& file, void* address, int pages, OVERLAPPED* request)
{
    return SubmitBuffer<std::byte>(device, file, address, pages, request);
}

ktl::StatusCode KXMWriteFileAsyncU(KXMHandle device, KXMFileHandle& file, void* address, int pages, OVERLAPPED* request)
{
    return SubmitBuffer<std::byte const>(device, file, address, pages, request);
}

ktl::StatusCode KXMReadFileScatterAsyncU(KXMHandle device, KXMFileHandle& file, KXMFileOffset fragments[],
                                        int count, OVERLAPPED* request)
{
    return Submit<std::byte>(device, file, fragments, count, request);
}

ktl::StatusCode KXMWriteFileGatherAsyncU(KXMHandle device, KXMFileHandle& file, KXMFileOffset fragments[],
                                        int count, OVERLAPPED* request)
{
    return Submit<std::byte const>(device, file, fragments, count, request);
}

ktl::StatusCode ktl::KxmFile::SubmitFlush(void* context, FlushCompletion done)
try
{
    if (!done) { return status::invalid_parameter; }
    auto token = Token();
    if (!token) { return status::invalid_handle; }
    ResolveFile(token)->GetFile().async_flush([context, done](std::error_code error, std::size_t) {
        done(context, error ? LinuxError::LinuxErrorToNTStatus(error.value()) : status::success);
    });
    return status::pending;
}
catch (std::bad_alloc const&) { return status::insufficient_resources; }
catch (std::system_error const& error) { return LinuxError::LinuxErrorToNTStatus(error.code().value()); }

ktl::StatusCode KXMFlushBuffersFileU(KXMHandle, KXMFileHandle& file)
try
{
    if (!file.IsOpen()) { return ktl::status::invalid_handle; }
    auto result = opensf::os::file::borrow(reinterpret_cast<std::intptr_t>(file.GetKxmHandle())).flush();
    return result ? ktl::status::success : LinuxError::LinuxErrorToNTStatus(result.error().value());
}
catch (std::bad_alloc const&) { return ktl::status::insufficient_resources; }
