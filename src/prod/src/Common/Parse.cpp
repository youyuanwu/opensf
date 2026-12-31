// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Parse.h"

#include "Common/StringLiteral.h"
#include "Common/TryParse.h"

import std;
import opensf.common.tracing;

namespace
{
    std::string NumericAscii(std::wstring_view input)
    {
        // Reject non-ASCII code units before narrowing: their low byte may be a digit.
        if (std::ranges::any_of(input, [](wchar_t ch) { return static_cast<unsigned>(ch) > 0x7f; })) return {};
        return std::string(input.begin(), input.end());
    }

    // Parsing also runs during shutdown, when locale-dependent conversions are unsafe.
    template<typename Number>
    bool ParseNumber(std::string_view input, Number & value, unsigned int base = 0)
    {
        value = 0;
        while (input.starts_with(' ')) input.remove_prefix(1);
        while (input.ends_with(' ')) input.remove_suffix(1);

        // from_chars handles a leading minus but not a plus or a hexadecimal prefix.
        if (input.starts_with('+'))
        {
            input.remove_prefix(1);
            if (input.starts_with('-')) return false;
        }

        Number parsed{};
        auto end = input.data() + input.size();
        std::from_chars_result result;
        if constexpr (std::is_integral_v<Number>)
        {
            if (base == 0 && (input.starts_with("0x") || input.starts_with("0X")))
            {
                input.remove_prefix(2);
                if (input.starts_with('-')) return false;
                base = 16;
            }
            if (base == 0) base = 10;
            if (base < 2 || base > 36) return false;
            result = std::from_chars(input.data(), end, parsed, static_cast<int>(base));
        }
        else
        {
            result = std::from_chars(input.data(), end, parsed);
            if (!std::isfinite(parsed)) return false;
        }

        if (result.ec != std::errc{} || result.ptr != end) return false;
        value = parsed;
        return true;
    }

    template <typename StringType>
    bool TraceParseReturnT(bool retval, Common::StringLiteral traceType, StringType const & input, const char* targetType, unsigned int base)
    {
        if (retval) return true;

        if (base)
        {
            Trace.WriteInfo(traceType, "failed to parse '{0}' as {1} with base = {2}", input, targetType, base);
        }
        else
        {
            Trace.WriteInfo(traceType, "failed to parse '{0}' as {1}", input, targetType);
        }
        return false;
    }
}

namespace Common
{
    bool TraceParseReturn(bool retval, StringLiteral traceType, std::wstring const & input, const char* targetType, unsigned int base)
    {
        return TraceParseReturnT(retval, traceType, input, targetType, base);
    }

    bool TraceParseReturn(bool retval, StringLiteral traceType, std::string const & input, const char* targetType, unsigned int base)
    {
        return TraceParseReturnT(retval, traceType, input, targetType, base);
    }

    bool TryParseUInt64(std::wstring const & str, /* [out] */ std::uint64_t & value, unsigned int base)
    {
        return ParseNumber(NumericAscii(str), value, base);
    }

    bool TryParseUInt64(std::string const & str, /* [out] */ std::uint64_t & value, unsigned int base)
    {
        return ParseNumber(str, value, base);
    }

    bool TryParseInt64(std::wstring const & str, /* [out] */ std::int64_t & value, unsigned int base)
    {
        return ParseNumber(NumericAscii(str), value, base);
    }

    bool TryParseInt64(std::string const & str, /* [out] */ std::int64_t & value, unsigned int base)
    {
        return ParseNumber(str, value, base);
    }

    bool TryParseDouble(std::wstring const & str, double& value)
    {
        return ParseNumber(NumericAscii(str), value);
    }

    bool TryParseDouble(std::string const & str, double& value)
    {
        return ParseNumber(str, value);
    }

    double Double_Parse(std::wstring const & str)
    {
        double result = 0;
        TraceParseReturn(TryParseDouble(str, result), __FUNCTION__, str, "double");
        return result;
    }

    double Double_Parse(std::string const & str)
    {
        double result = 0;
        TraceParseReturn(TryParseDouble(str, result), __FUNCTION__, str, "double");
        return result;
    }
}
