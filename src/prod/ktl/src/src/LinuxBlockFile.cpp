#include "KtlFile.h"
#include "LinuxBlockFile.h"

import std;
import opensf.os.system;

namespace
{
    namespace os = opensf::os;
    constexpr auto maxOffset = std::numeric_limits<std::int64_t>::max();

    template<class Visitor>
    ktl::StatusCode ForEachExtent(os::file const& file, std::uint64_t start, std::uint64_t length, Visitor visit)
    {
        for (;;)
        {
            auto batch = os::query_extents(file, start, length);
            if (!batch) { return LinuxError::LinuxErrorToNTStatus(batch.error().value()); }
            for (auto const& extent : std::span(batch->entries).first(batch->count))
            {
                auto status = visit(extent);
                if (!ktl::status::succeeded(status)) { return status; }
            }
            if (!batch->next) { return ktl::status::success; }
            length -= batch->next - start;
            start = batch->next;
        }
    }
}

namespace ktl
{
    ktl::StatusCode LinuxBlockFile::Open(std::wstring_view name, KBlockFile::CreateDisposition disposition,
                                  KBlockFile::CreateOptions options, bool sparse, bool writeThrough, std::uint64_t& size)
    try
    {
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

        auto access = KxmFile::Access::Automatic;
        if (sparse || (options & KBlockFile::eAlwaysUseFileSystem)) { access = KxmFile::Access::FileSystem; }
        else if (options & KBlockFile::eAvoidUseFileSystem) { access = KxmFile::Access::Direct; }
        auto fd = static_cast<int>(opened->native_handle());
        if (!kxm_.Open(fd, path.c_str(), access, writeThrough)) { return ktl::status::unsuccessful; }
        file_ = std::move(*opened);
        std::int64_t eof;
        status = GetEndOfFile(eof);
        if (!ktl::status::succeeded(status)) { return status; }
        const auto page = os::page_size();
        size = (static_cast<std::uint64_t>(eof) + page - 1) & ~(page - 1);
        return RefreshMapping(size);
    }
    catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }

    void LinuxBlockFile::Close()
    {
        if (kxm_.Close()) { file_.close(); }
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
        if (!resized) { return LinuxError::LinuxErrorToNTStatus(resized.error().value()); }
        return RefreshMapping(size);
    }

    ktl::StatusCode LinuxBlockFile::Resize(std::uint64_t oldSize, std::uint64_t newSize, bool sparse, KAllocator& allocator)
    {
        constexpr std::uint64_t block = KBlockFile::BlockSize;
        if (newSize > maxOffset - (block - 1)) { return ktl::status::file_too_large; }
        const auto end = (newSize + block - 1) & ~(block - 1);
        if (!sparse && newSize > oldSize)
        {
            if (auto error = os::preallocate(file_, end)) { return LinuxError::LinuxErrorToNTStatus(error.value()); }
            // Direct KXM reads bypass filesystem zero filling for unwritten extents.
            constexpr size_t chunk = 1024 * 1024;
            KIoBuffer::SPtr buffer;
            void* data;
            auto status = KIoBuffer::CreateSimple(chunk, buffer, data, allocator);
            if (!ktl::status::succeeded(status)) { return status; }
            std::memset(data, 0, chunk);
            for (auto offset = (oldSize + block - 1) & ~(block - 1); offset < end;)
            {
                auto count = std::min<std::uint64_t>(chunk, end - offset);
                auto written = file_.write_at(offset, {static_cast<std::byte const*>(data), count});
                if (!written) { return LinuxError::LinuxErrorToNTStatus(written.error().value()); }
                if (!*written || *written % block) { return ktl::status::unexpected_io_error; }
                offset += *written;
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
    {
        auto initial = results.size();
        return ForEachExtent(file_, start, length, [&](const os::file_extent& extent) -> ktl::StatusCode {
            if (results.size() > initial)
            {
                auto& previous = results.back();
                if (previous.Offset + previous.Length == extent.logical)
                {
                    previous.Length += extent.length;
                    return ktl::status::success;
                }
            }
            try { results.push_back({extent.logical, extent.length}); }
            catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
            return ktl::status::success;
        });
    }

    ktl::StatusCode LinuxBlockFile::RefreshMapping(std::uint64_t size)
    {
        if (kxm_.UsesFileSystem()) { return ktl::status::success; }
        std::vector<os::file_extent> extents;
        auto status = ForEachExtent(file_, 0, size, [&](const os::file_extent& extent) -> ktl::StatusCode {
            if (!extent.mapped) { return ktl::status::unsuccessful; }
            if (!extents.empty())
            {
                auto& previous = extents.back();
                if (previous.logical + previous.length == extent.logical &&
                    previous.physical + previous.length == extent.physical)
                {
                    previous.length += extent.length;
                    return ktl::status::success;
                }
            }
            try { extents.push_back(extent); }
            catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
            return ktl::status::success;
        });
        if (!ktl::status::succeeded(status)) { return status; }
        std::unique_lock lock(mappingLock_);
        mapping_.swap(extents);
        return ktl::status::success;
    }

    ktl::StatusCode LinuxBlockFile::SubmitDirect(KBlockFile::TransferType type, std::uint64_t offset,
                                         std::span<KxmFile::Fragment> buffers, IoRequest& completion)
    {
        const auto start = offset;
        std::array<KxmFile::Fragment, KxmFile::MaxFragments> fragments;
        size_t used = 0;
        const auto page = os::page_size();
        std::shared_lock lock(mappingLock_);
        auto extent = mapping_.begin();
        for (auto buffer : buffers)
        {
            std::uint64_t remaining = buffer.NumPages * page;
            while (remaining)
            {
                while (extent != mapping_.end() && offset >= extent->logical + extent->length) { ++extent; }
                if (extent == mapping_.end() || offset < extent->logical) { return ktl::status::invalid_parameter; }
                if (used == fragments.size()) { return ktl::status::no_more_entries; }
                auto delta = offset - extent->logical;
                auto length = std::min(remaining, extent->length - delta);
                if (length % page) { return ktl::status::invalid_parameter; }
                fragments[used++] = {buffer.UserAddress, extent->physical + delta, length / page};
                offset += length;
                buffer.UserAddress += length;
                remaining -= length;
            }
        }
        lock.unlock();
        return kxm_.Submit(type == KBlockFile::eWrite, start, std::span(fragments).first(used), completion);
    }

    ktl::StatusCode LinuxBlockFile::Submit(KBlockFile::TransferType type, std::uint64_t offset,
                                   std::span<KxmFile::Fragment> buffers, IoRequest& completion)
    {
        if (!CompletionHandle()) { return ktl::status::invalid_handle; }
        if (buffers.empty() || buffers.size() > KxmFile::MaxFragments) { return ktl::status::invalid_parameter; }
        if (kxm_.UsesFileSystem()) { return kxm_.Submit(type == KBlockFile::eWrite, offset, buffers, completion); }
        return SubmitDirect(type, offset, buffers, completion);
    }
}
