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
