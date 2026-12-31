// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <limits>
#include <string>
#include "Common/Throw.h"
#include "Common/TryParse.h"

namespace Common
{
    template <typename StringType>
    std::int64_t Int64_Parse(StringType const & str)
    {
        std::int64_t value;
        if (!TryParseInt64(str, value))
        {
            THROW_SYSTEM_ERROR(detail::ArithmeticOverflowError(), "Not a valid number");
        }

        return value;
    }

    template <int N>
    inline std::int64_t Int64_Parse(char const (&str)[N])
    {
        return Int64_Parse(std::string(str, N - 1));
    }

    template <int N>
    inline std::int64_t Int64_parse(wchar_t const (&str)[N])
    {
        return Int64_Parse(std::wstring(str, N - 1));
    }

    template <typename StringType>
    std::int32_t Int32_Parse(StringType const & value)
    {
        std::int64_t result = Int64_Parse(value);
        if (std::numeric_limits<std::int32_t>::min() <= result && result <= std::numeric_limits<std::int32_t>::max()) {
            return std::int32_t(result);
        }
        THROW_SYSTEM_ERROR(detail::ArithmeticOverflowError(), "value doesn't fit a Int32");
    }

    template <int N>
    inline std::int32_t Int32_Parse(char const (&str)[N])
    {
        return Int32_Parse(std::string(str, N - 1));
    }

    template <int N>
    inline std::int32_t Int32_Parse(wchar_t const (&str)[N])
    {
        return Int32_Parse(std::wstring(str, N - 1));
    }

    template <typename StringType>
    std::int16_t Int16_Parse(StringType const & value)
    {
        std::int64_t result = Int64_Parse(value);
        if (std::numeric_limits<std::int16_t>::min() <= result && result <= std::numeric_limits<std::int16_t>::max()) {
            return std::int16_t(result);
        }
        THROW_SYSTEM_ERROR(detail::ArithmeticOverflowError(), "value doesn't fit a Int16");
    }

    template <int N>
    inline std::int16_t Int16_Parse(char const (&str)[N])
    {
        return Int16_Parse(std::string(str, N - 1));
    }

    template <int N>
    inline std::int16_t Int16_Parse(wchar_t const (&str)[N])
    {
        return Int16_Parse(std::wstring(str, N - 1));
    }
        
    double Double_Parse(std::wstring const & value);
    double Double_Parse(std::string const & value);
}
