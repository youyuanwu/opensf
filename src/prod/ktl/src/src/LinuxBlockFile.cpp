#include "KtlFile.h"
#include "LinuxBlockFile.h"

import std;
import opensf.os.system;

namespace
{
    namespace os = opensf::os;
    constexpr auto maxOffset = std::numeric_limits<std::int64_t>::max();
}

namespace ktl
{
    ktl::StatusCode LinuxBlockFile::Open(std::wstring_view name, KBlockFile::CreateDisposition disposition,
                                  KBlockFile::CreateOptions options, bool writeThrough, std::uint64_t& size)
    try
    {
        if (options & KBlockFile::eAvoidUseFileSystem) { return ktl::status::not_supported; }
        std::filesystem::path path;
        auto status = file::path_status(name, path);
        if (!ktl::status::succeeded(status)) { return status; }
        const bool readOnly = options & KBlockFile::eReadOnly;
        if (readOnly && (disposition == KBlockFile::eCreateAlways || disposition == KBlockFile::eTruncateExisting))
        {
            return ktl::status::access_denied;
        }
        os::file_options native{
            .access = readOnly ? os::file_access::read : os::file_access::read_write,
            .direct_io = true,
            .permissions = std::filesystem::perms::owner_all,
            .write_through = writeThrough};
        switch (disposition)
        {
        case KBlockFile::eCreateNew: native.creation = os::file_creation::create_new; break;
        case KBlockFile::eCreateAlways: native.creation = os::file_creation::create_always; break;
        case KBlockFile::eOpenAlways: native.creation = os::file_creation::open_or_create; break;
        case KBlockFile::eOpenExisting: native.creation = os::file_creation::open_existing; break;
        case KBlockFile::eTruncateExisting: native.creation = os::file_creation::truncate_existing; break;
        default: return ktl::status::invalid_parameter;
        }
        auto opened = os::file::open(path, native);
        if (!opened) { return LinuxError::LinuxErrorToNTStatus(opened.error().value()); }

        auto bound = AsyncFileBinding::Bind(static_cast<int>(opened->native_handle()));
        if (!bound)
        {
            if (bound.error() == std::errc::not_supported) { return ktl::status::not_supported; }
            return LinuxError::LinuxErrorToNTStatus(bound.error().value());
        }
        async_ = std::move(*bound);
        file_ = std::move(*opened);
        std::int64_t eof;
        status = GetEndOfFile(eof);
        if (!ktl::status::succeeded(status)) { return status; }
        const auto page = os::page_size();
        size = (static_cast<std::uint64_t>(eof) + page - 1) & ~(page - 1);
        return ktl::status::success;
    }
    catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }

    void LinuxBlockFile::Close()
    {
        std::lock_guard guard(lock_);
        kxm_.Close();
        async_.reset();
        file_.close();
    }

    bool LinuxBlockFile::IsOpen()
    {
        std::lock_guard guard(lock_);
        return async_.has_value();
    }

    void* LinuxBlockFile::QueryFileHandle()
    {
        std::lock_guard guard(lock_);
        return async_ ? kxm_.Token(*async_) : nullptr;
    }

    std::optional<os::async_file> LinuxBlockFile::Binding()
    {
        std::lock_guard guard(lock_);
        if (!async_) { return std::nullopt; }
        return async_->file;
    }

    ktl::StatusCode LinuxBlockFile::GetEndOfFile(std::int64_t& size)
    {
        auto length = file_.size();
        if (!length) { return LinuxError::LinuxErrorToNTStatus(length.error().value()); }
        size = static_cast<std::int64_t>(*length);
        return ktl::status::success;
    }

    ktl::StatusCode LinuxBlockFile::SetEndOfFile(std::int64_t size)
    {
        auto resized = file_.resize(size);
        return resized ? ktl::status::success : LinuxError::LinuxErrorToNTStatus(resized.error().value());
    }

    ktl::StatusCode LinuxBlockFile::Resize(std::uint64_t oldSize, std::uint64_t newSize, bool sparse)
    {
        constexpr std::uint64_t block = KBlockFile::BlockSize;
        if (newSize > maxOffset - (block - 1)) { return ktl::status::file_too_large; }
        const auto end = (newSize + block - 1) & ~(block - 1);
        const bool allocate = !sparse && newSize > oldSize;
        if (allocate)
        {
            if (auto error = os::preallocate(file_, end)) { return LinuxError::LinuxErrorToNTStatus(error.value()); }
        }
        // Filesystem reads return zeroes for unwritten preallocated ranges.
        auto status = SetEndOfFile(end);
        if (!ktl::status::succeeded(status) || !allocate) { return status; }
        auto flushed = file_.flush();
        return flushed ? ktl::status::success : LinuxError::LinuxErrorToNTStatus(flushed.error().value());
    }

    ktl::StatusCode LinuxBlockFile::Trim(std::uint64_t start, std::uint64_t end)
    {
        if (start >= end) { return ktl::status::invalid_parameter; }
        auto error = os::punch_hole(file_, start, end - start);
        return error ? LinuxError::LinuxErrorToNTStatus(error.value()) : ktl::status::success;
    }

    ktl::StatusCode LinuxBlockFile::QueryAllocations(std::uint64_t start, std::uint64_t length,
                                              std::vector<KBlockFile::AllocatedRange>& results)
    try
    {
        const auto initial = results.size();
        for (;;)
        {
            auto batch = os::query_extents(file_, start, length);
            if (!batch) { return LinuxError::LinuxErrorToNTStatus(batch.error().value()); }
            for (auto const& extent : std::span(batch->entries).first(batch->count))
            {
                if (results.size() > initial && results.back().Offset + results.back().Length == extent.logical)
                {
                    results.back().Length += extent.length;
                }
                else { results.push_back({extent.logical, extent.length}); }
            }
            if (!batch->next) { return ktl::status::success; }
            length -= batch->next - start;
            start = batch->next;
        }
    }
    catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }

    ktl::StatusCode LinuxBlockFile::Submit(KBlockFile::TransferType type, std::uint64_t offset,
                                          std::span<std::span<std::byte> const> buffers, void* context, Completion done)
    try
    {
        auto file = Binding();
        if (!file) { return status::invalid_handle; }
        if (buffers.empty() || buffers.size() > MaxBuffers) { return status::invalid_parameter; }
        auto complete = [context, done](std::error_code error, std::size_t bytes) {
            // KTL treats EOF before any data as a failed request.
            done(context, error ? LinuxError::LinuxErrorToNTStatus(error.value())
                                : bytes ? status::success : status::internal_error);
        };
        if (type == KBlockFile::eWrite)
        {
            std::span<std::byte const> writes[MaxBuffers];
            std::copy(buffers.begin(), buffers.end(), writes);
            file->async_write_at(offset, {writes, buffers.size()}, complete);
        }
        else { file->async_read_at(offset, buffers, complete); }
        return status::pending;
    }
    catch (const std::bad_alloc&) { return status::insufficient_resources; }
    catch (const std::system_error& error) { return LinuxError::LinuxErrorToNTStatus(error.code().value()); }

    ktl::StatusCode LinuxBlockFile::SubmitFlush(void* context, Completion done)
    try
    {
        auto file = Binding();
        if (!file) { return status::invalid_handle; }
        file->async_flush([context, done](std::error_code error, std::size_t) {
            done(context, error ? LinuxError::LinuxErrorToNTStatus(error.value()) : status::success);
        });
        return status::pending;
    }
    catch (const std::bad_alloc&) { return status::insufficient_resources; }
    catch (const std::system_error& error) { return LinuxError::LinuxErrorToNTStatus(error.code().value()); }
}
