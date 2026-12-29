#pragma once

#include <stddef.h>
#include <stdint.h>

// Keep the ABI tag and define its typedef together: with MS extensions Clang
// otherwise exposes only its implicit _GUID forward declaration to importers.
typedef struct _GUID
{
    uint32_t Data1;
    uint16_t Data2;
    uint16_t Data3;
    uint8_t Data4[8];
} opensf_guid;

#ifdef __cplusplus
#include <string.h>

extern "C++"
{
    namespace opensf
    {
        using guid = ::opensf_guid;
    }

    static_assert(sizeof(opensf::guid) == 16 && alignof(opensf::guid) == 4);
    static_assert(offsetof(opensf::guid, Data1) == 0 && offsetof(opensf::guid, Data2) == 4);
    static_assert(offsetof(opensf::guid, Data3) == 6 && offsetof(opensf::guid, Data4) == 8);

    // The SDK comparison overloads return int, not bool.
    inline int operator==(opensf::guid const& left, opensf::guid const& right)
    {
        return memcmp(&left, &right, sizeof(left)) == 0;
    }

    inline int operator!=(opensf::guid const& left, opensf::guid const& right)
    {
        return !(left == right);
    }
}
#endif
