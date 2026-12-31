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
        using Fragment = KXMFileOffset;
        static constexpr auto MaxFragments = KXM_MAX_FILE_SG;

        ~KxmFile() { Close(); }
        bool Open(int fd, bool writeThrough);
        bool Close();
        void* Token() const { return file_.load(); }
        std::int32_t Flush();
        using FlushCompletion = void (*)(void*, std::int32_t);
        // Only a pending submission invokes the callback.
        std::int32_t SubmitFlush(void* context, FlushCompletion done);
        std::int32_t Submit(bool write, std::uint64_t offset, std::span<Fragment> fragments, _OVERLAPPED& request);

    private:
        KxmDevice device_;
        std::atomic<void*> file_{nullptr};
    };
}
