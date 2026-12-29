// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#if defined(PLATFORM_UNIX)
namespace DNS{
 
int IdnToUnicode(
    unsigned long dwFlags,
    LPCWSTR lpASCIICharStr,
    int cchASCIIChar,
    LPWSTR lpUnicodeCharStr,
    int cchUnicodeChar
);

int IdnToAscii(
    unsigned long dwFlags,
    LPCWSTR unicodestr,
    int unicodelength,
    LPWSTR asciistr,
    int asciisize
);

 
}
#endif
