#include <cstring>
#include <fcntl.h>
#include <linux/fs.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <unistd.h>
#include "KtlFile.h"
#include "LinuxBlockFile.h"

import std;

namespace
{
    constexpr auto maxOffset = std::numeric_limits<off_t>::max();

    template<class Visitor>
    ktl::StatusCode ForEachExtent(int fd, std::uint64_t start, std::uint64_t length, Visitor visit)
    {
        if (start > maxOffset || length > maxOffset - start) { return ktl::status::invalid_parameter; }
        const auto end = start + length;
        constexpr size_t batch = 32;
        alignas(fiemap) std::byte storage[sizeof(fiemap) + batch * sizeof(fiemap_extent)];
        auto map = reinterpret_cast<fiemap*>(storage);
        while (start < end)
        {
            *map = {};
            map->fm_start = start;
            map->fm_length = end - start;
            map->fm_flags = FIEMAP_FLAG_SYNC;
            map->fm_extent_count = batch;
            if (ioctl(fd, FS_IOC_FIEMAP, map) < 0) { return LinuxError::LinuxErrorToNTStatus(errno); }
            if (!map->fm_mapped_extents) { break; }
            for (unsigned i = 0; i < map->fm_mapped_extents; ++i)
            {
                const auto& extent = map->fm_extents[i];
                auto status = visit(extent);
                if (!ktl::status::succeeded(status)) { return status; }
            }
            const auto& last = map->fm_extents[map->fm_mapped_extents - 1];
            if (last.fe_flags & FIEMAP_EXTENT_LAST) { break; }
            auto next = last.fe_logical + last.fe_length;
            if (next <= start) { return ktl::status::unexpected_io_error; }
            start = next;
        }
        return ktl::status::success;
    }
}

namespace ktl
{
    ktl::StatusCode LinuxBlockFile::Open(std::wstring_view name, KBlockFile::CreateDisposition disposition,
                                  KBlockFile::CreateOptions options, bool sparse, bool writeThrough, std::uint64_t& size)
    {
        std::filesystem::path path;
        auto status = file::path_status(name, path);
        if (!ktl::status::succeeded(status)) { return status; }
        const bool readOnly = options & KBlockFile::eReadOnly;
        if (readOnly && (disposition == KBlockFile::eCreateAlways || disposition == KBlockFile::eTruncateExisting))
        {
            return ktl::status::access_denied;
        }
        int flags = O_DIRECT | O_CLOEXEC | (readOnly ? O_RDONLY : O_RDWR);
        if (writeThrough) { flags |= O_SYNC; }
        switch (disposition)
        {
        case KBlockFile::eCreateNew: flags |= O_CREAT | O_EXCL; break;
        case KBlockFile::eCreateAlways: flags |= O_CREAT | O_TRUNC; break;
        case KBlockFile::eOpenAlways: flags |= O_CREAT; break;
        case KBlockFile::eOpenExisting: break;
        case KBlockFile::eTruncateExisting: flags |= O_TRUNC; break;
        default: return ktl::status::invalid_parameter;
        }
        int fd = open(path.c_str(), flags, S_IRWXU);
        if (fd < 0) { return LinuxError::LinuxErrorToNTStatus(errno); }
        opensf::os::file opened;
        try { opened = opensf::os::file::adopt(fd, true); }
        catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }

        auto access = KxmFile::Access::Automatic;
        if (sparse || (options & KBlockFile::eAlwaysUseFileSystem)) { access = KxmFile::Access::FileSystem; }
        else if (options & KBlockFile::eAvoidUseFileSystem) { access = KxmFile::Access::Direct; }
        if (!kxm_.Open(fd, path.c_str(), access, writeThrough)) { return ktl::status::unsuccessful; }
        file_ = std::move(opened);
        std::int64_t eof;
        status = GetEndOfFile(eof);
        if (!ktl::status::succeeded(status)) { return status; }
        const std::uint64_t page = ::getpagesize();
        size = (static_cast<std::uint64_t>(eof) + page - 1) & ~(page - 1);
        return RefreshMapping(size);
    }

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
            auto fd = Descriptor();
            if (fallocate(fd, FALLOC_FL_KEEP_SIZE, 0, end) < 0) { return LinuxError::LinuxErrorToNTStatus(errno); }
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
                auto written = pwrite(fd, data, count, offset);
                if (written < 0 && errno == EINTR) { continue; }
                if (written < 0) { return LinuxError::LinuxErrorToNTStatus(errno); }
                if (!written || written % block) { return ktl::status::unexpected_io_error; }
                offset += written;
            }
            if (fsync(fd) < 0) { return LinuxError::LinuxErrorToNTStatus(errno); }
        }
        return SetEndOfFile(end);
    }

    ktl::StatusCode LinuxBlockFile::Trim(std::uint64_t start, std::uint64_t end)
    {
        if (start >= end || end > maxOffset) { return ktl::status::invalid_parameter; }
        if (fallocate(Descriptor(), FALLOC_FL_KEEP_SIZE | FALLOC_FL_PUNCH_HOLE, start, end - start) < 0)
        {
            return LinuxError::LinuxErrorToNTStatus(errno);
        }
        return ktl::status::success;
    }

    ktl::StatusCode LinuxBlockFile::QueryAllocations(std::uint64_t start, std::uint64_t length,
                                              std::vector<KBlockFile::AllocatedRange>& results)
    {
        auto initial = results.size();
        return ForEachExtent(Descriptor(), start, length, [&](const fiemap_extent& extent) -> ktl::StatusCode {
            if (results.size() > initial)
            {
                auto& previous = results.back();
                if (previous.Offset + previous.Length == extent.fe_logical)
                {
                    previous.Length += extent.fe_length;
                    return ktl::status::success;
                }
            }
            try { results.push_back({extent.fe_logical, extent.fe_length}); }
            catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
            return ktl::status::success;
        });
    }

    ktl::StatusCode LinuxBlockFile::RefreshMapping(std::uint64_t size)
    {
        if (kxm_.UsesFileSystem()) { return ktl::status::success; }
        std::vector<fiemap_extent> extents;
        auto status = ForEachExtent(Descriptor(), 0, size, [&](const fiemap_extent& extent) -> ktl::StatusCode {
            if (extent.fe_flags & (FIEMAP_EXTENT_NOT_ALIGNED | FIEMAP_EXTENT_DELALLOC | FIEMAP_EXTENT_UNKNOWN))
            {
                return ktl::status::unsuccessful;
            }
            if (!extents.empty())
            {
                auto& previous = extents.back();
                if (previous.fe_logical + previous.fe_length == extent.fe_logical &&
                    previous.fe_physical + previous.fe_length == extent.fe_physical)
                {
                    previous.fe_length += extent.fe_length;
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
        const auto page = static_cast<unsigned>(::getpagesize());
        std::shared_lock lock(mappingLock_);
        auto extent = mapping_.begin();
        for (auto buffer : buffers)
        {
            auto remaining = buffer.NumPages * page;
            while (remaining)
            {
                while (extent != mapping_.end() && offset >= extent->fe_logical + extent->fe_length) { ++extent; }
                if (extent == mapping_.end() || offset < extent->fe_logical) { return ktl::status::invalid_parameter; }
                if (used == fragments.size()) { return ktl::status::no_more_entries; }
                auto delta = offset - extent->fe_logical;
                auto length = std::min(remaining, extent->fe_length - delta);
                if (length % page) { return ktl::status::invalid_parameter; }
                fragments[used++] = {buffer.UserAddress, extent->fe_physical + delta, length / page};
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
