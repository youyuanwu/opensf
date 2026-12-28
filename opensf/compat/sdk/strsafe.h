// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <windows.h>
#include <string_view>

#define STRSAFE_MAX_CCH 2147483647
#define STRSAFE_E_INSUFFICIENT_BUFFER ((HRESULT)0x8007007AL)
#define STRSAFE_E_INVALID_PARAMETER ((HRESULT)0x80070057L)

typedef char *STRSAFE_LPSTR;
typedef const char *STRSAFE_LPCSTR;
typedef wchar_t *STRSAFE_LPWSTR;
typedef const wchar_t *STRSAFE_LPCWSTR;
typedef const char *STRSAFE_PCNZCH;
typedef const wchar_t *STRSAFE_PCNZWCH;

typedef char *NTSTRSAFE_PSTR;
typedef const char *NTSTRSAFE_PCSTR;
typedef wchar_t *NTSTRSAFE_PWSTR;
typedef const wchar_t *NTSTRSAFE_PCWSTR;
typedef const wchar_t *NTSTRSAFE_PCUWSTR;

inline HRESULT StringCchLengthW(wchar_t const* text, size_t limit, size_t* length)
{
    if (!text || !limit || limit > STRSAFE_MAX_CCH) { return STRSAFE_E_INVALID_PARAMETER; }
    size_t count = 0;
    while (count < limit && text[count]) { ++count; }
    if (count == limit) { return STRSAFE_E_INVALID_PARAMETER; }
    if (length) { *length = count; }
    return S_OK;
}

inline HRESULT StringCchCopyW(wchar_t* buffer, size_t capacity, wchar_t const* text)
{
    if (!buffer || !text || !capacity || capacity > STRSAFE_MAX_CCH) { return STRSAFE_E_INVALID_PARAMETER; }
    size_t length;
    auto fits = StringCchLengthW(text, capacity, &length) == S_OK;
    if (!fits) { length = capacity - 1; }
    std::wstring_view(text, length).copy(buffer, length);
    buffer[length] = L'\0';
    return fits ? S_OK : STRSAFE_E_INSUFFICIENT_BUFFER;
}
