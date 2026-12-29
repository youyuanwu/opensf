// Copyright (c) Microsoft Corporation. All rights reserved.

#include "WorkerPool.h"
#include "Common/Global.h"
#include <unistd.h>
#include <ktl.h>
#include <palerr.h>
#include <ktrace.h>
#include "KxmCompletionQueue.h"
#include "KXMUKApi.h"

import opensf.os.error;

using ktl::kxm::Direction;

namespace
{
    const auto pageSize = static_cast<std::uint32_t>(getpagesize());

    int Descriptor(KXMFileHandle& file)
    {
        return static_cast<int>(reinterpret_cast<std::intptr_t>(file.GetKxmHandle()));
    }

    std::uint64_t Offset(const OVERLAPPED& request)
    {
        return (static_cast<std::uint64_t>(request.OffsetHigh) << 32) | request.Offset;
    }
}

class KXMFileOperation : public KShared<KXMFileOperation>
{
    K_FORCE_SHARED(KXMFileOperation);

public:
    static NTSTATUS Submit(HANDLE device, KXMFileHandle& file, Direction direction,
                           const KXMFileOffset* fragments, int count, OVERLAPPED* request);

private:
    void Execute();

    HANDLE device_;
    KXMFileHandle::SPtr file_;
    Direction direction_;
    OVERLAPPED* request_;
    int count_;
    iovec buffers_[KXM_MAX_FILE_SG];
    std::uint64_t offsets_[KXM_MAX_FILE_SG];
};

KXMFileOperation::KXMFileOperation() = default;
KXMFileOperation::~KXMFileOperation() = default;

NTSTATUS KXMFileOperation::Submit(HANDLE device, KXMFileHandle& file, Direction direction,
                                  const KXMFileOffset* fragments, int count, OVERLAPPED* request)
{
    if (!request || !fragments || count <= 0 || count > KXM_MAX_FILE_SG) { return STATUS_INVALID_PARAMETER; }
    SPtr operation = _new(KXM_FILEHANDLE_TAG,
                          KtlSystemCoreImp::TryGetDefaultKtlSystemCore()->PagedAllocator()) KXMFileOperation();
    if (!operation) { return STATUS_INSUFFICIENT_RESOURCES; }
    operation->device_ = device;
    operation->file_ = &file;
    operation->direction_ = direction;
    operation->request_ = request;
    operation->count_ = count;

    // The caller may release the fragment array immediately. Completion byte counts are 32-bit.
    std::uint32_t total = 0;
    for (int i = 0; i < count; ++i)
    {
        const auto& fragment = fragments[i];
        if (!fragment.NumPages || fragment.NumPages > (UINT32_MAX - total) / pageSize)
        {
            return STATUS_INVALID_PARAMETER;
        }
        auto length = static_cast<std::uint32_t>(fragment.NumPages * pageSize);
        operation->buffers_[i] = {reinterpret_cast<void*>(fragment.UserAddress), length};
        operation->offsets_[i] = fragment.PhysicalAddress;
        total += length;
    }

    try
    {
        // Blocking file calls must not compete with the KTL workers that deliver completions.
        constexpr unsigned maxWorkers = 16;
        constexpr unsigned initialWorkers = 4;
        static auto pool = Common::make_global<opensf::worker_pool>(maxWorkers, initialWorkers);
        pool->post([operation = std::move(operation)] { operation->Execute(); });
        return STATUS_PENDING;
    }
    catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
    catch (std::system_error const& error) { return LinuxError::LinuxErrorToNTStatus(error.code().value()); }
}

void KXMFileOperation::Execute()
{
    std::uint32_t bytes = 0;
    auto transfer = [&](std::span<iovec> buffers, std::uint64_t offset) -> NTSTATUS
    {
        auto result = ktl::kxm::Transfer(Descriptor(*file_), direction_, buffers, offset);
        if (!result || !*result)
        {
            // EOF before any data is a failed KXM request, not a stale errno.
            auto error = result ? 0 : result.error().value();
            auto status = result ? STATUS_INTERNAL_ERROR : LinuxError::LinuxErrorToNTStatus(error);
            KDbgCheckpointWDataInformational(0, direction_ == Direction::Read ? "KXM read" : "KXM write",
                status, reinterpret_cast<std::uintptr_t>(file_.RawPtr()), offset, buffers.size(), error);
            return status;
        }
        bytes += static_cast<std::uint32_t>(*result);
        return STATUS_SUCCESS;
    };

    NTSTATUS status = STATUS_INVALID_HANDLE;
    if (file_->IsOpen())
    {
        if (file_->UseFileSystemOnly())
        {
            status = transfer({buffers_, static_cast<std::size_t>(count_)}, Offset(*request_));
        }
        else
        {
            // Physical extents need not be contiguous on disk.
            for (int i = 0; i < count_; ++i)
            {
                status = transfer({&buffers_[i], 1}, offsets_[i]);
                if (!NT_SUCCESS(status)) { break; }
            }
        }
    }
    if (!NT_SUCCESS(status))
    {
        KTraceFailedAsyncRequest(status, nullptr, static_cast<unsigned>(direction_),
                                 reinterpret_cast<std::uintptr_t>(file_.RawPtr()));
    }
    request_->Internal = status;
    request_->InternalHigh = bytes;
    auto error = ktl::kxm::Post(device_, file_->GetCompletionPort(), bytes, file_->GetCompletionKey(), request_);
    if (error)
    {
        KTraceFailedAsyncRequest(status, nullptr, error.value(), reinterpret_cast<std::uintptr_t>(file_.RawPtr()));
        KInvariant(!error);
    }
}

namespace
{
    NTSTATUS SubmitBuffer(HANDLE device, KXMFileHandle& file, Direction direction,
                          void* address, int pages, OVERLAPPED* request)
    {
        if (!request || pages <= 0) { return STATUS_INVALID_PARAMETER; }
        KXMFileOffset fragment{reinterpret_cast<std::uintptr_t>(address), Offset(*request),
                               static_cast<std::uint64_t>(pages)};
        return KXMFileOperation::Submit(device, file, direction, &fragment, 1, request);
    }
}

NTSTATUS KXMReadFileAsyncU(HANDLE device, KXMFileHandle& file, void* address, int pages, OVERLAPPED* request)
{
    return SubmitBuffer(device, file, Direction::Read, address, pages, request);
}

NTSTATUS KXMWriteFileAsyncU(HANDLE device, KXMFileHandle& file, void* address, int pages, OVERLAPPED* request)
{
    return SubmitBuffer(device, file, Direction::Write, address, pages, request);
}

NTSTATUS KXMReadFileScatterAsyncU(HANDLE device, KXMFileHandle& file, KXMFileOffset fragments[],
                                  int count, OVERLAPPED* request)
{
    return KXMFileOperation::Submit(device, file, Direction::Read, fragments, count, request);
}

NTSTATUS KXMWriteFileGatherAsyncU(HANDLE device, KXMFileHandle& file, KXMFileOffset fragments[],
                                  int count, OVERLAPPED* request)
{
    return KXMFileOperation::Submit(device, file, Direction::Write, fragments, count, request);
}

NTSTATUS KXMFlushBuffersFileU(HANDLE, KXMFileHandle& file)
{
    if (!file.IsOpen()) { return STATUS_INVALID_HANDLE; }
    if (fsync(Descriptor(file)) == 0) { return STATUS_SUCCESS; }
    auto error = opensf::os::errno_code();
    auto status = LinuxError::LinuxErrorToNTStatus(error.value());
    KTraceFailedAsyncRequest(status, nullptr, error.value(), reinterpret_cast<std::uintptr_t>(&file));
    return status;
}

NTSTATUS KXMCloseFileU(HANDLE, KXMFileHandle& file)
{
    if (!file.IsOpen()) { return STATUS_INVALID_HANDLE; }
    if (!file.UseFileSystemOnly()) { close(Descriptor(file)); }
    return STATUS_SUCCESS;
}
