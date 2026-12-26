#pragma once

#include <format>
#include <string>
#include "Common/VariableArgument.h"

namespace Common
{
    class NamingUri;
}

namespace Federation
{
    struct NodeId;
}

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

namespace opensf::detail
{
    template <class Char>
    struct sf_formatter : std::formatter<text_argument, Char>
    {
        template <class T, class Context>
        auto format(T const & value, Context & context) const
        {
            return std::formatter<text_argument, Char>::format(as_text(value), context);
        }
    };
}

template <class Char> struct std::formatter<Common::Guid, Char> : opensf::detail::sf_formatter<Char> {};
template <class Char> struct std::formatter<Common::ErrorCode, Char> : opensf::detail::sf_formatter<Char> {};
template <class Char> struct std::formatter<Common::TimeSpan, Char> : opensf::detail::sf_formatter<Char> {};
template <class Char> struct std::formatter<Common::DateTime, Char> : opensf::detail::sf_formatter<Char> {};
template <class Char> struct std::formatter<Common::StopwatchTime, Char> : opensf::detail::sf_formatter<Char> {};
template <class Char> struct std::formatter<Common::NamingUri, Char> : opensf::detail::sf_formatter<Char> {};
template <class Char> struct std::formatter<Federation::NodeId, Char> : opensf::detail::sf_formatter<Char> {};
