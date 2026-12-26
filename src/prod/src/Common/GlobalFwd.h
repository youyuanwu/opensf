#pragma once

#include <iosfwd>

namespace Common
{
    template <class T> class Global;
    typedef Global<std::string> GlobalString;
    typedef Global<std::wstring> GlobalWString;
}
