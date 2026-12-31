// Copyright (c) Microsoft Corporation. All rights reserved.

#include "WorkerPool.h"
#include "Common/Global.h"
#include <unistd.h>
#include <ktl.h>
#include <palerr.h>
#include <ktrace.h>
#include "KxmCompletionQueue.h"
#include "KxmFile.h"
#include "KXMUKApi.h"

import std;
import opensf.os.error;

using ktl::kxm::Direction;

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
    const auto pageSize = static_cast<std::uint32_t>(getpagesize());

    opensf::worker_pool& DevicePool()
    {
        constexpr unsigned maxWorkers = 16;
        constexpr unsigned initialWorkers = 4;
        static auto pool = Common::make_global<opensf::worker_pool>(maxWorkers, initialWorkers);
        return *pool;
    }

    int Descriptor(KXMFileHandle& file)
    {
        return static_cast<int>(reinterpret_cast<std::intptr_t>(file.GetKxmHandle()));
    }

    std::uint64_t Offset(const OVERLAPPED& request)
    {
        return (static_cast<std::uint64_t>(request.OffsetHigh) << 32) | request.Offset;
    }

    void Complete(KXMHandle device, KXMFileHandle& file, Direction direction,
                  OVERLAPPED* request, ktl::StatusCode status, std::uint32_t bytes)
    {
        if (!ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, nullptr, static_cast<unsigned>(direction),
                                     reinterpret_cast<std::uintptr_t>(&file));
        }
        request->Internal = status;
        request->InternalHigh = bytes;
        auto error = ktl::kxm::Post(device, file.GetCompletionPort(), bytes, file.GetCompletionKey(), request);
        if (error)
        {
            KTraceFailedAsyncRequest(status, nullptr, error.value(), reinterpret_cast<std::uintptr_t>(&file));
            KInvariant(!error);
        }
    }

    template<class Byte>
    void SubmitFile(KXMHandle device, KXMFileHandle& file, Direction direction,
                    const KXMFileOffset* fragments, int count, OVERLAPPED* request)
    {
        std::span<Byte> buffers[KXM_MAX_FILE_SG];
        for (int i = 0; i < count; ++i)
        {
            buffers[i] = {reinterpret_cast<Byte*>(fragments[i].UserAddress), fragments[i].NumPages * pageSize};
        }
        auto done = [device, owner = KXMFileHandle::SPtr(&file), direction, request]
            (std::error_code error, std::size_t bytes) {
            // KXM reports EOF before any data as failure, and no partial count on error.
            auto status = error ? LinuxError::LinuxErrorToNTStatus(error.value())
                                : bytes ? ktl::status::success : ktl::status::internal_error;
            Complete(device, *owner, direction, request, status, error ? 0 : static_cast<std::uint32_t>(bytes));
        };
        auto sequence = std::span(buffers, static_cast<std::size_t>(count));
        if constexpr (std::is_const_v<Byte>)
        {
            file.GetFile().async_write_at(Offset(*request), sequence, std::move(done));
        }
        else
        {
            file.GetFile().async_read_at(Offset(*request), sequence, std::move(done));
        }
    }
}

class KXMFileOperation : public KShared<KXMFileOperation>
{
    K_FORCE_SHARED(KXMFileOperation);

public:
    static ktl::StatusCode Submit(KXMHandle device, KXMFileHandle& file, Direction direction,
                           const KXMFileOffset* fragments, int count, OVERLAPPED* request);

private:
    void Execute();

    KXMHandle device_;
    KXMFileHandle::SPtr file_;
    Direction direction_;
    OVERLAPPED* request_;
    int count_;
    iovec buffers_[KXM_MAX_FILE_SG];
    std::uint64_t offsets_[KXM_MAX_FILE_SG];
};

KXMFileOperation::KXMFileOperation() = default;
KXMFileOperation::~KXMFileOperation() = default;

ktl::StatusCode KXMFileOperation::Submit(KXMHandle device, KXMFileHandle& file, Direction direction,
                                  const KXMFileOffset* fragments, int count, OVERLAPPED* request)
{
    if (!request || !fragments || count <= 0 || count > KXM_MAX_FILE_SG) { return ktl::status::invalid_parameter; }
    // Completion byte counts are 32-bit.
    std::uint32_t total = 0;
    for (int i = 0; i < count; ++i)
    {
        const auto& fragment = fragments[i];
        if (!fragment.NumPages || fragment.NumPages > (UINT32_MAX - total) / pageSize)
        {
            return ktl::status::invalid_parameter;
        }
        total += static_cast<std::uint32_t>(fragment.NumPages * pageSize);
    }

    try
    {
        if (file.UseFileSystemOnly())
        {
            if (!file.IsOpen()) { return ktl::status::invalid_handle; }
            if (direction == Direction::Read) { SubmitFile<std::byte>(device, file, direction, fragments, count, request); }
            else { SubmitFile<std::byte const>(device, file, direction, fragments, count, request); }
            return ktl::status::pending;
        }

        // Physical extents need not be contiguous on disk.
        SPtr operation = _new(KXM_FILEHANDLE_TAG,
                              KtlSystemCoreImp::TryGetDefaultKtlSystemCore()->PagedAllocator()) KXMFileOperation();
        if (!operation) { return ktl::status::insufficient_resources; }
        operation->device_ = device;
        operation->file_ = &file;
        operation->direction_ = direction;
        operation->request_ = request;
        operation->count_ = count;
        for (int i = 0; i < count; ++i)
        {
            const auto& fragment = fragments[i];
            operation->buffers_[i] = {reinterpret_cast<void*>(fragment.UserAddress), fragment.NumPages * pageSize};
            operation->offsets_[i] = fragment.PhysicalAddress;
        }
        DevicePool().post([operation = std::move(operation)] { operation->Execute(); });
        return ktl::status::pending;
    }
    catch (std::bad_alloc const&) { return ktl::status::insufficient_resources; }
    catch (std::system_error const& error) { return LinuxError::LinuxErrorToNTStatus(error.code().value()); }
}

void KXMFileOperation::Execute()
{
    std::uint32_t bytes = 0;
    auto transfer = [&](std::span<iovec> buffers, std::uint64_t offset) -> ktl::StatusCode
    {
        auto result = ktl::kxm::Transfer(Descriptor(*file_), direction_, buffers, offset);
        if (!result || !*result)
        {
            // EOF before any data is a failed KXM request, not a stale errno.
            auto error = result ? 0 : result.error().value();
            auto status = result ? ktl::status::internal_error : LinuxError::LinuxErrorToNTStatus(error);
            KDbgCheckpointWDataInformational(0, direction_ == Direction::Read ? "KXM read" : "KXM write",
                status, reinterpret_cast<std::uintptr_t>(file_.RawPtr()), offset, buffers.size(), error);
            return status;
        }
        bytes += static_cast<std::uint32_t>(*result);
        return ktl::status::success;
    };

    ktl::StatusCode status = ktl::status::invalid_handle;
    if (file_->IsOpen())
    {
        for (int i = 0; i < count_; ++i)
        {
            status = transfer({&buffers_[i], 1}, offsets_[i]);
            if (!ktl::status::succeeded(status)) { break; }
        }
    }
    Complete(device_, *file_, direction_, request_, status, bytes);
}

namespace
{
    ktl::StatusCode SubmitBuffer(KXMHandle device, KXMFileHandle& file, Direction direction,
                          void* address, int pages, OVERLAPPED* request)
    {
        if (!request || pages <= 0) { return ktl::status::invalid_parameter; }
        KXMFileOffset fragment{reinterpret_cast<std::uintptr_t>(address), Offset(*request),
                               static_cast<std::uint64_t>(pages)};
        return KXMFileOperation::Submit(device, file, direction, &fragment, 1, request);
    }
}

ktl::StatusCode KXMReadFileAsyncU(KXMHandle device, KXMFileHandle& file, void* address, int pages, OVERLAPPED* request)
{
    return SubmitBuffer(device, file, Direction::Read, address, pages, request);
}

ktl::StatusCode KXMWriteFileAsyncU(KXMHandle device, KXMFileHandle& file, void* address, int pages, OVERLAPPED* request)
{
    return SubmitBuffer(device, file, Direction::Write, address, pages, request);
}

ktl::StatusCode KXMReadFileScatterAsyncU(KXMHandle device, KXMFileHandle& file, KXMFileOffset fragments[],
                                  int count, OVERLAPPED* request)
{
    return KXMFileOperation::Submit(device, file, Direction::Read, fragments, count, request);
}

ktl::StatusCode KXMWriteFileGatherAsyncU(KXMHandle device, KXMFileHandle& file, KXMFileOffset fragments[],
                                  int count, OVERLAPPED* request)
{
    return KXMFileOperation::Submit(device, file, Direction::Write, fragments, count, request);
}

ktl::StatusCode ktl::KxmFile::SubmitFlush(void* context, FlushCompletion done)
try
{
    if (!done) { return status::invalid_parameter; }
    auto token = Token();
    if (!token) { return status::invalid_handle; }
    auto file = ResolveFile(token);
    if (file->UseFileSystemOnly())
    {
        file->GetFile().async_flush([context, done](std::error_code error, std::size_t) {
            done(context, error ? LinuxError::LinuxErrorToNTStatus(error.value()) : status::success);
        });
    }
    else if (device_.Get() == KXM_USER_EMULATION_FD)
    {
        DevicePool().post([file = std::move(file), context, done] {
            done(context, KXMFlushBuffersFileU(KXM_USER_EMULATION_FD, *file));
        });
    }
    else
    {
        return KXMFlushBuffersFileK(device_.Get(), file->GetKxmHandle());
    }
    return status::pending;
}
catch (std::bad_alloc const&) { return status::insufficient_resources; }
catch (std::system_error const& error) { return LinuxError::LinuxErrorToNTStatus(error.code().value()); }

ktl::StatusCode KXMFlushBuffersFileU(KXMHandle, KXMFileHandle& file)
{
    if (!file.IsOpen()) { return ktl::status::invalid_handle; }
    if (fsync(Descriptor(file)) == 0) { return ktl::status::success; }
    auto error = opensf::os::errno_code();
    auto status = LinuxError::LinuxErrorToNTStatus(error.value());
    KTraceFailedAsyncRequest(status, nullptr, error.value(), reinterpret_cast<std::uintptr_t>(&file));
    return status;
}

ktl::StatusCode KXMCloseFileU(KXMHandle, KXMFileHandle& file)
{
    if (!file.IsOpen()) { return ktl::status::invalid_handle; }
    if (!file.UseFileSystemOnly()) { close(Descriptor(file)); }
    return ktl::status::success;
}
