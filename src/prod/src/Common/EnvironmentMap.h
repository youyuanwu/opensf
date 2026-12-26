#pragma once

#include <map>
#include <string>
#include "Common/StringUtility.h"

namespace Common
{
    typedef std::map<std::wstring, std::wstring, Common::IsLessCaseInsensitiveComparer<std::wstring>> EnvironmentMap;
}
