#pragma once

#include <format>
#include <string>
#include "Common/VariableArgument.h"

namespace opensf
{
    // Like VariableArgument, this borrows the value for synchronous formatting.
    struct text_argument
    {
        Common::VariableArgument value;
        std::wstring to_utf16() const;
        std::string to_utf8() const;
    };

    inline text_argument as_text(Common::VariableArgument const & value)
    {
        return {value};
    }
}

template <>
struct std::formatter<opensf::text_argument> : std::formatter<std::string>
{
    auto format(opensf::text_argument const & arg, std::format_context & context) const
    {
        return std::formatter<std::string>::format(arg.to_utf8(), context);
    }
};

template <>
struct std::formatter<opensf::text_argument, wchar_t>
{
    constexpr auto parse(std::wformat_parse_context & context)
    {
        auto first = context.begin();
        if (first == context.end() || *first == L'}')
        {
            return first;
        }

        useString_ = true;
        return stringFormatter_.parse(context);
    }

    constexpr void set_debug_format()
    {
        useString_ = true;
        stringFormatter_.set_debug_format();
    }

    std::wformat_context::iterator format(opensf::text_argument const & arg, std::wformat_context & context) const;

private:
    std::formatter<std::wstring, wchar_t> stringFormatter_;
    bool useString_ = false;
};
