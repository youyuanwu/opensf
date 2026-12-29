#pragma once

#include <atomic>
#include <cstdint>
#include <span>
#include <KxmRequest.h>
#include "KxmDevice.h"

namespace ktl
{
    // Owns the KXM token, not the filesystem descriptor supplied by LinuxBlockFile.
    class KxmFile final
    {
    public:
        enum class Access { Automatic, FileSystem, Direct };
        using Fragment = KXMFileOffset;
        static constexpr auto MaxFragments = KXM_MAX_FILE_SG;

        ~KxmFile() { Close(); }
        bool Open(int fd, const char* path, Access access, bool writeThrough);
        bool Close();
        void* Token() const { return file_.load(); }
        bool UsesFileSystem() const { return filesystem_; }
        std::int32_t UseFileSystem(int fd);
        std::int32_t Flush();
        std::int32_t Submit(bool write, std::uint64_t offset, std::span<Fragment> fragments, _OVERLAPPED& request);

    private:
        KxmDevice device_;
        std::atomic<void*> file_{nullptr};
        bool filesystem_ = false;
        bool writeThrough_ = false;
    };
}
