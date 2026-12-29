#include <algorithm>
#include <array>
#include <cstring>
#include <fcntl.h>
#include <limits>
#include <linux/fs.h>
#include <mutex>
#include <sys/stat.h>
#include <unistd.h>
#include "LinuxBlockFile.h"
#include "KtlFile.h"

namespace
{
    constexpr auto maxOffset = std::numeric_limits<off_t>::max();

    template<class Visitor>
    NTSTATUS ForEachExtent(int fd, std::uint64_t start, std::uint64_t length, Visitor visit)
    {
        if (start > maxOffset || length > maxOffset - start) { return STATUS_INVALID_PARAMETER; }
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
                if (!NT_SUCCESS(status)) { return status; }
            }
            const auto& last = map->fm_extents[map->fm_mapped_extents - 1];
            if (last.fe_flags & FIEMAP_EXTENT_LAST) { break; }
            auto next = last.fe_logical + last.fe_length;
            if (next <= start) { return STATUS_UNEXPECTED_IO_ERROR; }
            start = next;
        }
        return STATUS_SUCCESS;
    }

    NTSTATUS SubmitFragments(HANDLE device, HANDLE file, KBlockFile::TransferType type,
                             std::span<KXMFileOffset> fragments, OVERLAPPED& completion)
    {
        auto submit = type == KBlockFile::eWrite ? KXMWriteFileGatherAsync : KXMReadFileScatterAsync;
        return submit(device, file, fragments.data(), static_cast<int>(fragments.size()), &completion);
    }
}

namespace ktl
{
    NTSTATUS LinuxBlockFile::Open(std::wstring_view name, KBlockFile::CreateDisposition disposition,
                                  KBlockFile::CreateOptions options, bool sparse, bool writeThrough, std::uint64_t& size)
    {
        std::filesystem::path path;
        auto status = file::path_status(name, path);
        if (!NT_SUCCESS(status)) { return status; }
        const bool readOnly = options & KBlockFile::eReadOnly;
        if (readOnly && (disposition == KBlockFile::eCreateAlways || disposition == KBlockFile::eTruncateExisting))
        {
            return STATUS_ACCESS_DENIED;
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
        default: return STATUS_INVALID_PARAMETER;
        }
        fd_ = open(path.c_str(), flags, S_IRWXU);
        if (fd_ < 0) { return LinuxError::LinuxErrorToNTStatus(errno); }

        writeThrough_ = writeThrough;
        std::uint32_t mode = sparse || (options & KBlockFile::eAlwaysUseFileSystem) ? KXMFLAG_USE_FILESYSTEM_ONLY : 0;
        if (!mode && (options & KBlockFile::eAvoidUseFileSystem)) { mode = KXMFLAG_AVOID_FILESYSTEM; }
        auto handle = KXMCreateFile(device_.Get(), fd_, path.c_str(), nullptr, false,
                                    writeThrough ? BLOCK_FLUSH : BLOCK_NOFLUSH, 0, mode);
        if (handle == INVALID_HANDLE_VALUE)
        {
            close(fd_);
            fd_ = -1;
            return STATUS_UNSUCCESSFUL;
        }
        file_ = handle;
        // KXM can fall back to filesystem I/O when the block device is inaccessible.
        filesystem_ = (mode & KXMFLAG_USE_FILESYSTEM_ONLY) != 0;
        std::int64_t eof;
        status = GetEndOfFile(eof);
        if (!NT_SUCCESS(status)) { return status; }
        const std::uint64_t page = ::getpagesize();
        size = (static_cast<std::uint64_t>(eof) + page - 1) & ~(page - 1);
        return RefreshMapping(size);
    }

    void LinuxBlockFile::Close()
    {
        if (auto handle = file_.exchange(nullptr))
        {
            KXMCloseFile(device_.Get(), handle);
            close(fd_);
            fd_ = -1;
        }
    }

    NTSTATUS LinuxBlockFile::UseFileSystem()
    {
        auto old = CompletionHandle();
        if (!old) { return STATUS_INVALID_HANDLE; }
        if (filesystem_) { return STATUS_SUCCESS; }

        HANDLE port;
        std::uintptr_t key;
        std::uint32_t threads;
        KXMGetCompletionPortInfo(old, port, key, threads);
        std::uint32_t mode = KXMFLAG_USE_FILESYSTEM_ONLY;
        auto replacement = KXMCreateFile(device_.Get(), fd_, nullptr, nullptr, false,
                                         writeThrough_ ? BLOCK_FLUSH : BLOCK_NOFLUSH, 0, mode);
        if (replacement == INVALID_HANDLE_VALUE) { return STATUS_UNSUCCESSFUL; }
        auto registered = KXMCreateIoCompletionPort(device_.Get(), replacement, port, key, threads);
        if (!registered || registered == INVALID_HANDLE_VALUE)
        {
            KXMCloseFile(device_.Get(), replacement);
            return STATUS_UNSUCCESSFUL;
        }
        file_ = replacement;
        filesystem_ = true;
        KXMCloseFile(device_.Get(), old);
        return STATUS_SUCCESS;
    }

    NTSTATUS LinuxBlockFile::GetEndOfFile(std::int64_t& size)
    {
        struct stat info;
        if (fstat(fd_, &info) < 0) { return LinuxError::LinuxErrorToNTStatus(errno); }
        size = info.st_size;
        return STATUS_SUCCESS;
    }

    NTSTATUS LinuxBlockFile::SetEndOfFile(std::int64_t size)
    {
        if (ftruncate(fd_, size) < 0) { return LinuxError::LinuxErrorToNTStatus(errno); }
        return RefreshMapping(size);
    }

    NTSTATUS LinuxBlockFile::Resize(std::uint64_t oldSize, std::uint64_t newSize, bool sparse, KAllocator& allocator)
    {
        constexpr std::uint64_t block = KBlockFile::BlockSize;
        if (newSize > maxOffset - (block - 1)) { return STATUS_FILE_TOO_LARGE; }
        const auto end = (newSize + block - 1) & ~(block - 1);
        if (!sparse && newSize > oldSize)
        {
            if (fallocate(fd_, FALLOC_FL_KEEP_SIZE, 0, end) < 0) { return LinuxError::LinuxErrorToNTStatus(errno); }
            // Direct KXM reads bypass filesystem zero filling for unwritten extents.
            constexpr size_t chunk = 1024 * 1024;
            KIoBuffer::SPtr buffer;
            void* data;
            auto status = KIoBuffer::CreateSimple(chunk, buffer, data, allocator);
            if (!NT_SUCCESS(status)) { return status; }
            std::memset(data, 0, chunk);
            for (auto offset = (oldSize + block - 1) & ~(block - 1); offset < end;)
            {
                auto count = std::min<std::uint64_t>(chunk, end - offset);
                auto written = pwrite(fd_, data, count, offset);
                if (written < 0 && errno == EINTR) { continue; }
                if (written < 0) { return LinuxError::LinuxErrorToNTStatus(errno); }
                if (!written || written % block) { return STATUS_UNEXPECTED_IO_ERROR; }
                offset += written;
            }
            if (fsync(fd_) < 0) { return LinuxError::LinuxErrorToNTStatus(errno); }
        }
        return SetEndOfFile(end);
    }

    NTSTATUS LinuxBlockFile::Flush()
    {
        auto handle = CompletionHandle();
        return handle ? KXMFlushBuffersFile(device_.Get(), handle) : STATUS_INVALID_HANDLE;
    }

    NTSTATUS LinuxBlockFile::Trim(std::uint64_t start, std::uint64_t end)
    {
        if (start >= end || end > maxOffset) { return STATUS_INVALID_PARAMETER; }
        if (fallocate(fd_, FALLOC_FL_KEEP_SIZE | FALLOC_FL_PUNCH_HOLE, start, end - start) < 0)
        {
            return LinuxError::LinuxErrorToNTStatus(errno);
        }
        return STATUS_SUCCESS;
    }

    NTSTATUS LinuxBlockFile::QueryAllocations(std::uint64_t start, std::uint64_t length,
                                              std::vector<KBlockFile::AllocatedRange>& results)
    {
        auto initial = results.size();
        return ForEachExtent(fd_, start, length, [&](const fiemap_extent& extent) -> NTSTATUS {
            if (results.size() > initial)
            {
                auto& previous = results.back();
                if (previous.Offset + previous.Length == extent.fe_logical)
                {
                    previous.Length += extent.fe_length;
                    return STATUS_SUCCESS;
                }
            }
            try { results.push_back({extent.fe_logical, extent.fe_length}); }
            catch (const std::bad_alloc&) { return STATUS_INSUFFICIENT_RESOURCES; }
            return STATUS_SUCCESS;
        });
    }

    NTSTATUS LinuxBlockFile::RefreshMapping(std::uint64_t size)
    {
        if (filesystem_) { return STATUS_SUCCESS; }
        std::vector<fiemap_extent> extents;
        auto status = ForEachExtent(fd_, 0, size, [&](const fiemap_extent& extent) -> NTSTATUS {
            if (extent.fe_flags & (FIEMAP_EXTENT_NOT_ALIGNED | FIEMAP_EXTENT_DELALLOC | FIEMAP_EXTENT_UNKNOWN))
            {
                return STATUS_UNSUCCESSFUL;
            }
            if (!extents.empty())
            {
                auto& previous = extents.back();
                if (previous.fe_logical + previous.fe_length == extent.fe_logical &&
                    previous.fe_physical + previous.fe_length == extent.fe_physical)
                {
                    previous.fe_length += extent.fe_length;
                    return STATUS_SUCCESS;
                }
            }
            try { extents.push_back(extent); }
            catch (const std::bad_alloc&) { return STATUS_INSUFFICIENT_RESOURCES; }
            return STATUS_SUCCESS;
        });
        if (!NT_SUCCESS(status)) { return status; }
        std::unique_lock lock(mappingLock_);
        mapping_.swap(extents);
        return STATUS_SUCCESS;
    }

    NTSTATUS LinuxBlockFile::SubmitDirect(HANDLE handle, KBlockFile::TransferType type, std::uint64_t offset,
                                         std::span<KXMFileOffset> buffers, OVERLAPPED& completion)
    {
        std::array<KXMFileOffset, KXM_MAX_FILE_SG> fragments;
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
                if (extent == mapping_.end() || offset < extent->fe_logical) { return STATUS_INVALID_PARAMETER; }
                if (used == fragments.size()) { return STATUS_NO_MORE_ENTRIES; }
                auto delta = offset - extent->fe_logical;
                auto length = std::min(remaining, extent->fe_length - delta);
                if (length % page) { return STATUS_INVALID_PARAMETER; }
                fragments[used++] = {buffer.UserAddress, extent->fe_physical + delta, length / page};
                offset += length;
                buffer.UserAddress += length;
                remaining -= length;
            }
        }
        lock.unlock();
        return SubmitFragments(device_.Get(), handle, type, std::span(fragments).first(used), completion);
    }

    NTSTATUS LinuxBlockFile::Submit(KBlockFile::TransferType type, std::uint64_t offset,
                                   std::span<KXMFileOffset> buffers, OVERLAPPED& completion)
    {
        auto handle = CompletionHandle();
        if (!handle) { return STATUS_INVALID_HANDLE; }
        if (buffers.empty() || buffers.size() > KXM_MAX_FILE_SG) { return STATUS_INVALID_PARAMETER; }
        completion.Offset = static_cast<std::uint32_t>(offset);
        completion.OffsetHigh = static_cast<std::uint32_t>(offset >> 32);
        if (filesystem_) { return SubmitFragments(device_.Get(), handle, type, buffers, completion); }
        return SubmitDirect(handle, type, offset, buffers, completion);
    }
}
