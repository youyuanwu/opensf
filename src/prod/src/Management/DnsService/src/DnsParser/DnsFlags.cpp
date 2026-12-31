// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsParserTypes.h"

import std;

using namespace DNS;

void DnsFlags::SetFlag(/* [out] */ std::uint16_t& flags, DNS_FLAG flag)
{
    flags |= flag;
}

void DnsFlags::UnsetFlag(/* [out] */ std::uint16_t& flags, DNS_FLAG flag)
{
    flags &= ~flag;
}

bool DnsFlags::IsFlagSet(/* [in] */ std::uint16_t flags, DNS_FLAG flag)
{
    return ((flags & flag) == flag);
}

void DnsFlags::SetResponseCode(/* [out] */ std::uint16_t& flags, DNS_RESPONSE_CODE code)
{
    flags &= ~0xf;
    flags |= (code & 0xf);
}

std::uint16_t DnsFlags::GetResponseCode(/* [in] */ std::uint16_t flags)
{
    flags &= 0xf;
    return flags;
}

bool DnsFlags::IsSuccessResponseCode(/* [in] */ std::uint16_t rc)
{
    return (rc == DnsFlags::RC_NOERROR || rc == DnsFlags::RC_NXDOMAIN);
}
