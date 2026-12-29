#pragma once

#include <KXMApi.h>

namespace ktl
{
    // KXM file and queue descriptors must belong to the same open device.
    class KxmDevice final
    {
    public:
        KxmDevice();
        ~KxmDevice();
        KxmDevice(KxmDevice const&) = delete;
        KxmDevice& operator=(KxmDevice const&) = delete;

        HANDLE Get() const { return handle_; }

    private:
        HANDLE handle_;
    };
}
