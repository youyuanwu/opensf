#pragma once

#include <cstdint>

#ifndef __KERNEL__
#include <stdint.h>

// The tag is part of the C++ callback ABI. KXM returns the original request pointer.
struct _OVERLAPPED
{
    std::uintptr_t Internal;
    std::uintptr_t InternalHigh;
    union {
        struct
        {
            std::uint32_t Offset;
            std::uint32_t OffsetHigh;
        };
        void* Pointer;
    };
    void* hEvent;

#ifdef __cplusplus
    std::int32_t Status() const noexcept { return static_cast<std::int32_t>(Internal); }
    void SetStatus(std::int32_t status) noexcept { Internal = status; }
#endif
};
#endif

#define KXM_MAX_FILE_SG 256

typedef struct _KXMFileOffset
{
    unsigned long long UserAddress;
    unsigned long long PhysicalAddress;
    unsigned long long NumPages;
} KXMFileOffset;
