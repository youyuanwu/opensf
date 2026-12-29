#include "KxmFile.h"
#include "KXMApi.h"

namespace ktl
{
    bool KxmFile::Open(int fd, const char* path, Access access, bool writeThrough)
    {
        if (Token()) { return false; }
        std::uint32_t mode = 0;
        if (access == Access::FileSystem) { mode = KXMFLAG_USE_FILESYSTEM_ONLY; }
        if (access == Access::Direct) { mode = KXMFLAG_AVOID_FILESYSTEM; }
        auto file = KXMCreateFile(device_.Get(), fd, path, nullptr, false,
                                  writeThrough ? BLOCK_FLUSH : BLOCK_NOFLUSH, 0, mode);
        if (file == INVALID_HANDLE_VALUE) { return false; }
        // Direct access can fall back to the supplied filesystem descriptor.
        filesystem_ = (mode & KXMFLAG_USE_FILESYSTEM_ONLY) != 0;
        writeThrough_ = writeThrough;
        file_ = file;
        return true;
    }

    bool KxmFile::Close()
    {
        auto file = file_.exchange(nullptr);
        if (!file) { return false; }
        KXMCloseFile(device_.Get(), file);
        return true;
    }

    NTSTATUS KxmFile::UseFileSystem(int fd)
    {
        auto old = Token();
        if (!old) { return STATUS_INVALID_HANDLE; }
        if (filesystem_) { return STATUS_SUCCESS; }

        HANDLE port;
        std::uintptr_t key;
        std::uint32_t threads;
        KXMGetCompletionPortInfo(old, port, key, threads);
        std::uint32_t mode = KXMFLAG_USE_FILESYSTEM_ONLY;
        auto replacement = KXMCreateFile(device_.Get(), fd, nullptr, nullptr, false,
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

    NTSTATUS KxmFile::Flush()
    {
        auto file = Token();
        return file ? KXMFlushBuffersFile(device_.Get(), file) : STATUS_INVALID_HANDLE;
    }

    NTSTATUS KxmFile::Submit(bool write, std::uint64_t offset, std::span<Fragment> fragments, OVERLAPPED& request)
    {
        auto file = Token();
        if (!file) { return STATUS_INVALID_HANDLE; }
        if (fragments.empty() || fragments.size() > MaxFragments) { return STATUS_INVALID_PARAMETER; }
        request.Offset = static_cast<std::uint32_t>(offset);
        request.OffsetHigh = static_cast<std::uint32_t>(offset >> 32);
        auto submit = write ? KXMWriteFileGatherAsync : KXMReadFileScatterAsync;
        return submit(device_.Get(), file, fragments.data(), static_cast<int>(fragments.size()), &request);
    }
}
