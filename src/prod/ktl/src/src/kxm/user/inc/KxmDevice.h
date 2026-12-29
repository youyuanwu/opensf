#pragma once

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

        void* Get() const { return handle_; }

    private:
        void* handle_;
    };
}
