#pragma once

#include <atomic>
#include <optional>
#include "KxmDevice.h"

import opensf.os.async_file;

namespace ktl
{
    // Retain the legacy QueryFileHandle token without routing block transfers through it.
    class KxmFile final
    {
    public:
        ~KxmFile() { Close(); }
        std::optional<opensf::os::async_file> Open(int fd, bool writeThrough);
        bool Close();
        void* Token() const { return file_.load(); }

    private:
        KxmDevice device_;
        std::atomic<void*> file_{nullptr};
    };
}
