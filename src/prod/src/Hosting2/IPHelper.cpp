// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;


module opensf.hosting.addresses;

import std;
import opensf.common.formatting;
import opensf.common.strings;

using namespace Common;
using namespace Hosting2;

bool IPHelper::TryParse(const std::wstring &ipString, unsigned int &ip)
{
    unsigned int dig1, dig2, dig3, dig4;

    std::vector<std::wstring> ipAddressParts;
    StringUtility::Split<std::wstring>(ipString, ipAddressParts, L".");
    if (ipAddressParts.size() != 4)
    {
        return false;
    }

    if (StringUtility::TryFromWString<unsigned int>(ipAddressParts[0], dig1) &&
        StringUtility::TryFromWString<unsigned int>(ipAddressParts[1], dig2) &&
        StringUtility::TryFromWString<unsigned int>(ipAddressParts[2], dig3) &&
        StringUtility::TryFromWString<unsigned int>(ipAddressParts[3], dig4))
    {
        if (dig1 > 255 || dig2 > 255 || dig3 > 255 || dig4 > 255)
        {
            return false;
        }

        ip = (dig1 <<= 24) | (dig2 <<= 16) | (dig3 <<= 8) | dig4;
    }
    else
    {
        return false;
    }

    return true;
}

std::wstring IPHelper::Format(unsigned int ip)
{
    return wformatString(L"{0}.{1}.{2}.{3}",
        (ip >> 24) & 0xFF,
        (ip >> 16) & 0xFF,
        (ip >> 8) & 0xFF,
        ip & 0xFF);
}

bool IPHelper::TryParseCIDR(const std::wstring &cidr, unsigned int &baseIp, int &maskNum)
{
    unsigned int dig1, dig2, dig3, dig4;

    // split cidr format string into base ip and mask
    std::vector<std::wstring> segments;
    StringUtility::Split<std::wstring>(cidr, segments, L"//");
    if (segments.size() != 2)
    {
        return false;
    }

    if (!StringUtility::TryFromWString<int>(segments[1], maskNum))
    {
        return false;
    }

    std::vector<std::wstring> ipAddressParts;
    StringUtility::Split<std::wstring>(segments[0], ipAddressParts, L".");
    if (ipAddressParts.size() != 4)
    {
        return false;
    }

    if (StringUtility::TryFromWString<unsigned int>(ipAddressParts[0], dig1) &&
        StringUtility::TryFromWString<unsigned int>(ipAddressParts[1], dig2) &&
        StringUtility::TryFromWString<unsigned int>(ipAddressParts[2], dig3) &&
        StringUtility::TryFromWString<unsigned int>(ipAddressParts[3], dig4))
    {
        if (dig1 > 255 || dig2 > 255 || dig3 > 255 || dig4 > 255)
        {
            return false;
        }

        baseIp = (dig1 <<= 24) | (dig2 <<= 16) | (dig3 <<= 8) | dig4;
    }
    else
    {
        return false;
    }

    return true;
}

std::wstring IPHelper::FormatCIDR(unsigned int ip, int maskNum)
{
    return wformatString(L"{0} / {1}", Format(ip), maskNum);
}
