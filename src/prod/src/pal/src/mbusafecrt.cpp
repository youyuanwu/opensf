// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "mbusafecrt.h"
#include "util/pal_string_util.h"
#include <charconv>

PALIMPORT int __cdecl _wtoi(const WCHAR *s)
{
    // Unlike SF's integer parser, the CRT accepts whitespace and a decimal prefix.
    auto text = Pal::utf16to8(s);
    auto first = text.find_first_not_of(" \t\n\r\f\v");
    if (first == std::string::npos) return 0;
    if (text[first] == '+')
    {
        ++first;
        if (first == text.size() || text[first] == '-') return 0;
    }

    int value = 0;
    std::from_chars(text.data() + first, text.data() + text.size(), value);
    return value;
}

