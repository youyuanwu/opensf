// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#if defined(PLATFORM_UNIX)
namespace DNS{
 
int IdnToUnicode(
    /* [in] */ unsigned long dwFlags,
    /* [in] */ LPCWSTR lpASCIICharStr,
    /* [in] */ int cchASCIIChar,
    /* [out] */ LPWSTR lpUnicodeCharStr,
    /* [in] */ int cchUnicodeChar
);

int IdnToAscii(
    /* [in] */ unsigned long dwFlags,
    /* [in] */ LPCWSTR unicodestr,
    /* [in] */ int unicodelength,
    /* [out] */ LPWSTR asciistr,
    /* [in] */ int asciisize
);

 
}
#endif
