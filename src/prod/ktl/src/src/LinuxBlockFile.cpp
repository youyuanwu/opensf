#include "KtlFile.h"
#include "KtlAsyncFile.h"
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
                                  KBlockFile::CreateOptions options, bool sparse, bool writeThrough, std::uint64_t& size)
    try
    {
        if (!sparse && !(options & KBlockFile::eAlwaysUseFileSystem) && (options & KBlockFile::eAvoidUseFileSystem))
        {
            return ktl::status::not_supported;
        }
        std::filesystem::path path;
        auto status = file::path_status(name, path);
        if (!ktl::status::succeeded(status)) { return status; }
        const bool readOnly = options & KBlockFile::eReadOnly;
        const bool truncate = disposition == KBlockFile::eCreateAlways || disposition == KBlockFile::eTruncateExisting;
        if (readOnly && truncate) { return ktl::status::access_denied; }
        os::file_options native{
            .access = readOnly ? os::file_access::read : os::file_access::read_write,
            .direct_io = true,
            .permissions = std::filesystem::perms::owner_all,
            .write_through = writeThrough,
            .allow_sparse_creation = false};
        switch (disposition)
        {
        case KBlockFile::eCreateNew: native.creation = os::file_creation::create_new; break;
        case KBlockFile::eCreateAlways:
        case KBlockFile::eOpenAlways: native.creation = os::file_creation::open_or_create; break;
        case KBlockFile::eTruncateExisting:
        case KBlockFile::eOpenExisting: native.creation = os::file_creation::open_existing; break;
        default: return ktl::status::invalid_parameter;
        }
        // A missing io_uring backend must not leave an empty file behind.
        if (native.creation != os::file_creation::open_existing) { GetAsyncFileService(); }
        auto opened = os::file::open(path, native);
        if (!opened) { return LinuxError::LinuxErrorToNTStatus(opened.error().value()); }

        auto bound = GetAsyncFileService().bind(*opened);
        if (!bound)
        {
            if (bound.error() == std::errc::not_supported) { return ktl::status::not_supported; }
            return LinuxError::LinuxErrorToNTStatus(bound.error().value());
        }
        auto eof = opened->size();
        if (!eof) { return LinuxError::LinuxErrorToNTStatus(eof.error().value()); }
        if (sparse && !readOnly)
        {
            if (auto error = os::enable_sparse(*opened)) { return ToStatus(error); }
        }
        // Truncate the bound inode, never a path that might have been replaced.
        if (truncate)
        {
            auto resized = opened->resize(0);
            if (!resized) { return LinuxError::LinuxErrorToNTStatus(resized.error().value()); }
        }
        const auto page = os::page_size();
        size = truncate ? 0 : (*eof + page - 1) & ~(page - 1);
        async_ = std::move(*bound);
        file_ = std::move(*opened);
        return ktl::status::success;
    }
    catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
    catch (const std::system_error& error) { return ToStatus(error.code()); }

    void LinuxBlockFile::Close()
    {
        std::lock_guard guard(lock_);
        async_.reset();
        file_.close();
    }

    ktl::StatusCode LinuxBlockFile::EnableSparse()
    {
        std::lock_guard guard(lock_);
        if (!async_) { return status::invalid_handle; }
        return ToStatus(os::enable_sparse(file_));
    }

    std::optional<os::async_file> LinuxBlockFile::Binding()
    {
        std::lock_guard guard(lock_);
        return async_;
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

    ktl::StatusCode LinuxBlockFile::Resize(std::uint64_t oldSize, std::uint64_t newSize, bool sparse, KAllocator& allocator)
    {
        constexpr std::uint64_t block = KBlockFile::BlockSize;
        if (newSize > maxOffset - (block - 1)) { return ktl::status::file_too_large; }
        const auto end = (newSize + block - 1) & ~(block - 1);
        if (!sparse && newSize > oldSize)
        {
            if (auto error = os::preallocate(file_, end)) { return LinuxError::LinuxErrorToNTStatus(error.value()); }
            // Older direct-device readers cannot rely on filesystem zeroes for unwritten extents.
            auto offset = (oldSize + block - 1) & ~(block - 1);
            if (offset < end)
            {
                auto chunk = static_cast<std::uint32_t>(std::min<std::uint64_t>(MaxIoSize, end - offset));
                KIoBuffer::SPtr buffer;
                void* data;
                auto status = KIoBuffer::CreateSimple(chunk, buffer, data, allocator);
                if (!ktl::status::succeeded(status)) { return status; }
                std::memset(data, 0, chunk);
                while (offset < end)
                {
                    auto count = std::min<std::uint64_t>(chunk, end - offset);
                    auto written = file_.write_at(offset, {static_cast<const std::byte*>(data), count});
                    if (!written) { return LinuxError::LinuxErrorToNTStatus(written.error().value()); }
                    if (!*written || *written % block) { return ktl::status::unexpected_io_error; }
                    offset += *written;
                }
            }
            auto flushed = file_.flush();
            if (!flushed) { return LinuxError::LinuxErrorToNTStatus(flushed.error().value()); }
        }
        return SetEndOfFile(end);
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

    ktl::StatusCode LinuxBlockFile::ToStatus(std::error_code error)
    {
        return error ? LinuxError::LinuxErrorToNTStatus(error.value()) : status::success;
    }
}
