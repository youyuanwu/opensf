// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsParserTypes.h"

import std;

using namespace DNS;

void DnsFlags::SetFlag(USHORT& flags, DNS_FLAG flag)
{
    flags |= flag;
}

void DnsFlags::UnsetFlag(USHORT& flags, DNS_FLAG flag)
{
    flags &= ~flag;
}

bool DnsFlags::IsFlagSet(USHORT flags, DNS_FLAG flag)
{
    return ((flags & flag) == flag);
}

void DnsFlags::SetResponseCode(USHORT& flags, DNS_RESPONSE_CODE code)
{
    flags &= ~0xf;
    flags |= (code & 0xf);
}

USHORT DnsFlags::GetResponseCode(USHORT flags)
{
    flags &= 0xf;
    return flags;
}

bool DnsFlags::IsSuccessResponseCode(USHORT rc)
{
    return (rc == DnsFlags::RC_NOERROR || rc == DnsFlags::RC_NXDOMAIN);
}
