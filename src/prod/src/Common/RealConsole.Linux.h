// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <iosfwd>
#include <span>
#include "Common/TextWriter.h"

namespace Common
{
    namespace Color
    {
        enum Enum
        {
            fgBlue    = 0x01,
            fgGreen   = 0x02,
            fgRed     = 0x04,
            fgYellow  = fgRed | fgGreen,
            fgIntense = 0x08,

            bgBlue    = fgBlue << 4,
            bgGreen   = fgGreen << 4,
            bgRed     = fgRed << 4,
            bgYellow  = bgRed | bgGreen,
            bgIntense = fgIntense << 4,
        };
    };

    class RealConsole : public TextWriter
    {
        void * inHandle_;
        void * outHandle_;
        int consoleOutput_;
        std::uint32_t currentColor_ = 0;

    public:
        RealConsole();

        void SetColor(std::uint32_t color);

        std::uint32_t Color() const
        {
            return currentColor_;
        }

        int Read() const;
        bool ReadLine( std::wstring& buffer ) const;
        void WriteAsciiBuffer(/* [in] */ std::span<char const> buffer) override;
        void WriteUnicodeBuffer(/* [in] */ std::span<wchar_t const> buffer) override;

        void Flush() override
        {
        }
    };
}
