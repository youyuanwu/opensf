// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Types.h"
#include "DnsValidateName.h"

import std;
import opensf.dns.text;

DNS::DNSNAME_STATUS DNS::IsDnsNameValid(LPCWSTR name)
{
    if (!name) return DNSNAME_INVALID_NAME;
    auto bytes = opensf::dns::to_utf8(name, 255);
    if (!bytes || bytes->empty()) return DNSNAME_INVALID_NAME;
    if (*bytes == ".") return DNSNAME_VALID;

    auto status = DNSNAME_VALID;
    std::size_t labelLength = 0;
    for (unsigned char ch : *bytes)
    {
        if (ch == '.')
        {
            if (!labelLength) return DNSNAME_INVALID_NAME;
            labelLength = 0;
            continue;
        }
        if (++labelLength > 63) return DNSNAME_INVALID_NAME;

        // Conversion already validated multibyte characters. Only ASCII has
        // additional restrictions, with underscores allowed for service names.
        if (ch >= 0x80 || (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
            (ch >= '0' && ch <= '9') || ch == '-') continue;
        if (ch != '_') status = DNSNAME_INVALID_NAME_CHAR;
        else if (status == DNSNAME_VALID) status = DNSNAME_NON_RFC_NAME;
    }
    return status;
}
