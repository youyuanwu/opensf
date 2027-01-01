// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

#pragma once

// Only the hash overloads that depend on full KTL text and checksum types remain here.
inline std::uint32_t
K_DefaultHashFunction(/* [in] */ const KMemRef& Mem)
{
    return KChecksum::Crc32(Mem._Address, Mem._Size, 0);
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ const KWString& Str)
{
    KMemRef Mem;
    Mem._Address = static_cast<wchar_t*>(Str);
    Mem._Size = Str.Length();
    return K_DefaultHashFunction(Mem);
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ KStringView& StrView)
{
    KMemRef Mem;
    Mem._Address = static_cast<wchar_t*>(StrView);
    Mem._Size = StrView.Length() * 2;
    return K_DefaultHashFunction(Mem);
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ const KStringView& StrView)
{
    KMemRef Mem;
    Mem._Address = static_cast<wchar_t*>(StrView);
    Mem._Size = StrView.Length() * 2;
    return K_DefaultHashFunction(Mem);
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ KString::SPtr const & StrSPtr)
{
    return K_DefaultHashFunction(*StrSPtr);
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ KString::CSPtr const & StrCSPtr)
{
    return K_DefaultHashFunction(*StrCSPtr);
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ KUriView& UriView)
{
    KStringView strView = UriView;
    return K_DefaultHashFunction(strView);
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ const KUriView& UriView)
{
    KStringView strView = UriView.Get(KUriView::eRaw);
    return K_DefaultHashFunction(strView);
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ KUri::SPtr const & UriView)
{
    KStringView strView = *UriView;
    return K_DefaultHashFunction(strView);
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ KUri::CSPtr const & UriView)
{
    return K_DefaultHashFunction(*UriView);
}
