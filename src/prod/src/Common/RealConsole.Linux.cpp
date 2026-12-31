// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/RealConsole.Linux.h"

#include <cstdio>
#include "Common/Global.h"
#include "Common/GlobalFwd.h"
#include "Common/Throw.h"

import std;
import opensf.common.strings;
import opensf.os.error;

using namespace Common;

using ColorMap = std::map<std::uint32_t, std::string>;

static ColorMap* CreateColorMap()
{
    ColorMap* result = new ColorMap();
    result->insert(std::make_pair(Color::fgBlue,    "34"));
    result->insert(std::make_pair(Color::fgYellow,  "33"));
    result->insert(std::make_pair(Color::fgGreen,   "32"));
    result->insert(std::make_pair(Color::fgRed,     "31"));
    result->insert(std::make_pair(Color::fgIntense, "1"));
    result->insert(std::make_pair(Color::bgBlue,    "44"));
    result->insert(std::make_pair(Color::bgYellow,  "43"));
    result->insert(std::make_pair(Color::bgGreen,   "42"));
    result->insert(std::make_pair(Color::bgRed,     "41"));
    result->insert(std::make_pair(Color::bgIntense, "1"));
    
    return result;
}

static Global<ColorMap> colorMap(CreateColorMap());
static const GlobalString escSequence = make_global<std::string>("\033[");

void RealConsole::SetColor(std::uint32_t color)
{
    currentColor_ = color;
    std::string seq = *escSequence;

    // intense
    if (color & Color::fgIntense || color & Color::bgIntense)
    {
        seq += (*colorMap)[Color::fgIntense];
    }
    
    // color
    color = color & (~Color::fgIntense) & (~Color::bgIntense);
    seq += ";" + (*colorMap)[color] + "m";
    WriteAsciiBuffer(seq);
}

int RealConsole::Read() const
{
    for (;;)
    {
        int ch = std::getchar();
        if (ch != EOF || !std::ferror(stdin)) { return ch; }
        auto error = opensf::os::errno_code();
        std::clearerr(stdin);
        if (error != std::errc::interrupted) { THROW_SYSTEM_ERROR(error, "Console read failed"); }
    }
}

bool RealConsole::ReadLine(std::wstring& buffer) const
{
    std::string ansiBuffer;
    for (int ch = Read(); ch != EOF && ch != '\n'; ch = Read())
    {
        ansiBuffer += static_cast<char>(ch);
    }
    
    StringUtility::Utf8ToUtf16(ansiBuffer, buffer);
    return buffer.size() > 0;
}

void RealConsole::WriteAsciiBuffer(/* [in] */ std::span<char const> buffer)
{
    if (buffer.empty()) return;
    std::fwrite(buffer.data(), 1, buffer.size(), stdout);
    std::fflush(stdout);
}

void RealConsole::WriteUnicodeBuffer(/* [in] */ std::span<wchar_t const> buffer)
{
    if (buffer.empty()) return;
    std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t> converter;
    WriteAsciiBuffer(converter.to_bytes(std::u16string(buffer.begin(), buffer.end())));
}

