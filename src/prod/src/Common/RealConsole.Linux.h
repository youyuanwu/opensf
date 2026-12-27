// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <iosfwd>
#include <span>
#include <wincon.h>
#include "Common/TextWriter.h"

namespace Common
{
    namespace Color
    {
        enum Enum
        {
            fgBlue    = FOREGROUND_BLUE,
            fgGreen   = FOREGROUND_GREEN,
            fgRed     = FOREGROUND_RED,
            fgYellow  = FOREGROUND_RED | FOREGROUND_GREEN,
            fgIntense = FOREGROUND_INTENSITY,

            bgBlue    = BACKGROUND_BLUE,
            bgGreen   = BACKGROUND_GREEN,
            bgRed     = BACKGROUND_RED,
            bgYellow  = BACKGROUND_RED | BACKGROUND_GREEN,
            bgIntense = BACKGROUND_INTENSITY,
        };
    };

    class RealConsole : public TextWriter
    {
        ::HANDLE inHandle_;
        ::HANDLE outHandle_;
        BOOL consoleOutput_;
        DWORD currentColor_;

    public:
        RealConsole();

        void SetColor(DWORD color);

        DWORD Color() const
        {
            return currentColor_;
        }

        int Read() const;
        bool ReadLine( std::wstring& buffer ) const;
        void WriteAsciiBuffer(std::span<char const> buffer) override;
        void WriteUnicodeBuffer(std::span<wchar_t const> buffer) override;

        void Flush() override
        {
        }
    };
}
