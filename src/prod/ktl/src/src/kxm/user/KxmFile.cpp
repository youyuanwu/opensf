#include "KxmFile.h"
#include "KXMApi.h"

import std;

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
        if (file == KXM_INVALID_HANDLE_VALUE) { return false; }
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

    ktl::StatusCode KxmFile::UseFileSystem(int fd)
    {
        auto old = Token();
        if (!old) { return ktl::status::invalid_handle; }
        if (filesystem_) { return ktl::status::success; }

        KXMHandle port;
        std::uintptr_t key;
        std::uint32_t threads;
        KXMGetCompletionPortInfo(old, port, key, threads);
        std::uint32_t mode = KXMFLAG_USE_FILESYSTEM_ONLY;
        auto replacement = KXMCreateFile(device_.Get(), fd, nullptr, nullptr, false,
                                         writeThrough_ ? BLOCK_FLUSH : BLOCK_NOFLUSH, 0, mode);
        if (replacement == KXM_INVALID_HANDLE_VALUE) { return ktl::status::unsuccessful; }
        auto registered = KXMCreateIoCompletionPort(device_.Get(), replacement, port, key, threads);
        if (!registered || registered == KXM_INVALID_HANDLE_VALUE)
        {
            KXMCloseFile(device_.Get(), replacement);
            return ktl::status::unsuccessful;
        }
        file_ = replacement;
        filesystem_ = true;
        KXMCloseFile(device_.Get(), old);
        return ktl::status::success;
    }

    ktl::StatusCode KxmFile::Flush()
    {
        auto file = Token();
        return file ? KXMFlushBuffersFile(device_.Get(), file) : ktl::status::invalid_handle;
    }

    ktl::StatusCode KxmFile::Submit(bool write, std::uint64_t offset, std::span<Fragment> fragments, OVERLAPPED& request)
    {
        auto file = Token();
        if (!file) { return ktl::status::invalid_handle; }
        if (fragments.empty() || fragments.size() > MaxFragments) { return ktl::status::invalid_parameter; }
        request.Offset = static_cast<std::uint32_t>(offset);
        request.OffsetHigh = static_cast<std::uint32_t>(offset >> 32);
        auto submit = write ? KXMWriteFileGatherAsync : KXMReadFileScatterAsync;
        return submit(device_.Get(), file, fragments.data(), static_cast<int>(fragments.size()), &request);
    }
}
