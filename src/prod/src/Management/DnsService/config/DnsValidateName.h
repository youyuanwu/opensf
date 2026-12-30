// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace DNS
{
    enum DNSNAME_STATUS : std::uint16_t
    {
        DNSNAME_VALID,
        DNSNAME_NON_RFC_NAME,
        DNSNAME_INVALID_NAME_CHAR,
        DNSNAME_INVALID_NAME
    };

    DNSNAME_STATUS IsDnsNameValid(/* [in] */ wchar_t const * name);
}
