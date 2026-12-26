// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>
#include "Common/StringLiteral.h"
#include "Common/TextWriter.h"
#include "Common/VariableArgument.h"

namespace Common
{
    namespace detail
    {
        struct format_handler
        {
            template <typename T, typename... Args>
            std::string operator()(T const & value, Args const &... args) const
            {
                std::string result;
                StringWriterA(result).Write(value, args...);
                return result;
            }
        };

        struct wformat_handler
        {
            template <typename T>
            std::wstring operator()(T const & value) const
            {
                std::wstring result;
                StringWriter(result).Write(value);
                return result;
            }

            template <typename... Args> requires (sizeof...(Args) > 0)
            std::wstring operator()(StringLiteral format, Args const &... args) const
            {
                std::wstring result;
                StringWriter(result).Write(format, args...);
                return result;
            }

            template <typename... Args> requires (sizeof...(Args) > 0)
            std::wstring operator()(std::wstring const & format, Args const &... args) const
            {
                auto utf8 = ToUtf8(format);
                return (*this)(StringLiteral(utf8.data(), utf8.data() + utf8.size()), args...);
            }

        private:
            static std::string ToUtf8(std::wstring const & format);
        };
    }

    extern detail::format_handler & formatString;
    extern detail::wformat_handler & wformatString;
}
