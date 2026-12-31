#include <ktl.h>
#include "KXMUKApi.h"
#include "KxmFile.h"

import std;

namespace ktl
{
    std::optional<opensf::os::async_file> KxmFile::Open(int fd, bool writeThrough)
    {
        if (Token()) { return std::nullopt; }
        std::uint32_t mode = KXMFLAG_USE_FILESYSTEM_ONLY;
        auto file = KXMCreateFile(device_.Get(), fd, nullptr, nullptr, false,
                                  writeThrough ? BLOCK_FLUSH : BLOCK_NOFLUSH, 0, mode);
        if (file == KXM_INVALID_HANDLE_VALUE) { return std::nullopt; }
        auto binding = ResolveFile(file)->GetFile();
        file_ = file;
        return binding;
    }

    bool KxmFile::Close()
    {
        auto file = file_.exchange(nullptr);
        if (!file) { return false; }
        KXMCloseFile(device_.Get(), file);
        return true;
    }
}
