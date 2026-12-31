#pragma once
#include <cstdint>

#include <ktl.h>
#include "IDnsTracer.h"

#define TAG 'SSND'
#define FabricSchemeName L"fabric:"

namespace DNS
{
    std::uint8_t CompareKString(KString::SPtr const &, KString::SPtr const &);
}
