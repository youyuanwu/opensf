// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <span>
#include <string>
#include <utility>
#include <windows.h>
#include "Common/Throw.h"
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
            fgIntense = FOREGROUND_INTENSITY,

            bgBlue    = BACKGROUND_BLUE,
            bgGreen   = BACKGROUND_GREEN,
            bgRed     = BACKGROUND_RED,
            bgIntense = BACKGROUND_INTENSITY,
        };
    };

    class RealConsole : public TextWriter
    {
        ::HANDLE inHandle_;
        ::HANDLE outHandle_;
        BOOL consoleOutput_;

    public:
        RealConsole() :
            inHandle_( GetStdHandle( STD_INPUT_HANDLE )),
            outHandle_( GetStdHandle( STD_OUTPUT_HANDLE ))
        {
            DWORD consoleMode;
            consoleOutput_ = GetConsoleMode(outHandle_, &consoleMode);
        }

        void SetColor( DWORD color )
        {
            ::SetConsoleTextAttribute( outHandle_, ::WORD( color )) ;
        }

        ::DWORD Color() const
        {
            ::CONSOLE_SCREEN_BUFFER_INFO info;
            GetConsoleScreenBufferInfo( outHandle_, &info );
            return info.wAttributes;
        }

        int Read() const
        {
            wchar_t ch;
            ::DWORD count;

            CHK_WBOOL( ::ReadConsoleW( inHandle_, &ch, 1, &count, nullptr ));
            return count == 0 ? -1 : ch;
        }

        bool ReadLine( std::wstring& buffer ) const
        {
            ::DWORD count;
            buffer.resize( 256 );
            CHK_WBOOL(
                ::ReadConsoleW( inHandle_, &buffer[0], ( int )buffer.size(), &count, nullptr ));
            buffer.resize( count );
            return count > 0;
        }

#pragma prefast(push) // Begin disable Warning 38020 - ANSI API ('WriteConsoleA') should not be called from Unicode modules    
#pragma prefast(disable:38020, "Explicitly called by WriteLine and Write formatters")
        void WriteAsciiBuffer(/* [in] */ std::span<char const> buffer) override
        {
            if (buffer.empty()) return;
            coding_error_if_not(std::in_range<DWORD>(buffer.size()), "Console write exceeds the byte count limit");
            DWORD unused = 0;
            if(consoleOutput_)
            {
                ::WriteConsoleA(outHandle_, buffer.data(), static_cast<DWORD>(buffer.size()), &unused, nullptr);
            }
            else
            {
                WriteFile(outHandle_, buffer.data(), static_cast<DWORD>(buffer.size()), &unused, nullptr);
            }
        }
#pragma prefast(pop) // end disable Warning 38020 - ANSI API ('WriteConsoleA') should not be called from Unicode modules

        void WriteUnicodeBuffer(/* [in] */ std::span<wchar_t const> buffer) override
        {
            if (buffer.empty()) return;
            if(consoleOutput_)
            {
                coding_error_if_not(std::in_range<DWORD>(buffer.size()), "Console write exceeds the character count limit");
                DWORD unused = 0;
                ::WriteConsoleW(outHandle_, buffer.data(), static_cast<DWORD>(buffer.size()), &unused, nullptr);
            }
            else
            {
                coding_error_if_not(std::in_range<int>(buffer.size()), "Console conversion exceeds the character count limit");
                auto count = static_cast<int>(buffer.size());
                int size = ::WideCharToMultiByte(CP_ACP, 0, buffer.data(), count, nullptr, 0, nullptr, nullptr);
                CHK_WBOOL(size);
                std::string ansiVersion(size, '\0');
                CHK_WBOOL(::WideCharToMultiByte(CP_ACP, 0, buffer.data(), count, ansiVersion.data(), size, nullptr, nullptr));
                WriteAsciiBuffer(ansiVersion);
            }
        }

        void Flush() override
        {
        }
    };
}
