#include "KxmFile.h"
#include "KXMApi.h"

import std;

namespace ktl
{
    bool KxmFile::Open(int fd, bool writeThrough)
    {
        if (Token()) { return false; }
        std::uint32_t mode = KXMFLAG_USE_FILESYSTEM_ONLY;
        auto file = KXMCreateFile(device_.Get(), fd, nullptr, nullptr, false,
                                  writeThrough ? BLOCK_FLUSH : BLOCK_NOFLUSH, 0, mode);
        if (file == KXM_INVALID_HANDLE_VALUE) { return false; }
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
