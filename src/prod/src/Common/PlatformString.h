#pragma once

#include <string>
#include "Common/GlobalFwd.h"
#include "Common/StringLiteral.h"

namespace Common
{
#ifdef PLATFORM_UNIX
    using StringT = std::string;
    using StringLiteralT = StringLiteral;
    using GlobalStringT = GlobalString;
#else
    using StringT = std::wstring;
    using StringLiteralT = WStringLiteral;
    using GlobalStringT = GlobalWString;
#endif
}
