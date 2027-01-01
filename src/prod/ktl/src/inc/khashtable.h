// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

#pragma once

// Only the URI overloads still need the legacy declarations.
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
