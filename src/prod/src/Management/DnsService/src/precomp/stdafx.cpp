// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsTypes.h"

import std;

using namespace DNS;

std::uint8_t DNS::CompareKString(
    /* [in] */ const KString::SPtr& spKeyOne,
    /* [in] */ const KString::SPtr& spKeyTwo
)
{
    if (*spKeyOne == *spKeyTwo)
    {
        return true;
    }

    return false;
}
