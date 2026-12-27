#pragma once

#include "Common/Types.h"
#include <ktl.h>
#include "IDnsTracer.h"

#define TAG 'SSND'
#define FabricSchemeName L"fabric:"

namespace DNS
{
    BOOLEAN CompareKString(KString::SPtr const &, KString::SPtr const &);
    int WSAAPI closesocket(SOCKET s);
}
