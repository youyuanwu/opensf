// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <cstdint>
#include <string>

export module opensf.hosting.addresses;
import std;

export namespace Hosting2
{
    class IPHelper
    {
    public:
        static bool TryParse(const std::wstring &ipString, unsigned int &ip);
        static std::wstring Format(unsigned int ip);
        static bool TryParseCIDR(const std::wstring &cidr, unsigned int &baseIp, int &maskNum);
        static std::wstring FormatCIDR(unsigned int ip, int maskNum);
    };

    class MACHelper
    {
    public:
        static bool TryParse(const std::wstring & macString, std::uint64_t & mac);
        static std::wstring Format(std::uint64_t mac);
    };
}
