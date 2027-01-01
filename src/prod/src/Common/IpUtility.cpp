// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/IpUtility.h"
#include "Common/Endpoint.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/IpAddressPrefix.h"

import std;
import opensf.common.strings;
import opensf.os.network;
import opensf.win32.errors;

using namespace Common;

ErrorCode IpUtility::GetDnsServers(
    /* [out] */ std::vector<std::wstring> & list
    )
{
    auto servers = opensf::os::ipv4_dns_servers();
    if (!servers) { return ErrorCode::FromWin32Error(servers.error().value()); }
    for (auto const & server : *servers) { list.push_back(StringUtility::Utf8ToUtf16(server)); }
    return ErrorCode::Success();
}

static ErrorCode CopyAdapterAddresses(
    std::expected<opensf::os::adapter_addresses, std::error_code> const & adapters,
    std::map<std::wstring, std::vector<std::wstring>> & map)
{
    if (!adapters)
    {
        if (adapters.error() == std::errc::operation_not_supported) { return ErrorCodeValue::NotImplemented; }
        return ErrorCode::FromWin32Error(adapters.error().value());
    }

    for (auto const & [name, addresses] : *adapters)
    {
        std::vector<std::wstring> values;
        values.reserve(addresses.size());
        for (auto const & address : addresses) { values.push_back(StringUtility::Utf8ToUtf16(address)); }
        map.emplace(StringUtility::Utf8ToUtf16(name), std::move(values));
    }
    return ErrorCode::Success();
}

ErrorCode IpUtility::GetDnsServersPerAdapter(
    /* [out] */ std::map<std::wstring, std::vector<std::wstring>> & map
    )
{
    return CopyAdapterAddresses(opensf::os::ipv4_dns_servers_by_adapter(), map);
}

ErrorCode IpUtility::GetIpAddressesPerAdapter(
    /* [out] */ std::map<std::wstring, std::vector<Common::IPPrefix>> & map,
    bool byFriendlyName
    )
{
    auto adapters = opensf::os::ipv4_addresses_by_adapter(byFriendlyName);
    if (!adapters) { return ErrorCode::FromWin32Error(adapters.error().value()); }
    for (auto const & [name, prefixes] : *adapters)
    {
        std::vector<IPPrefix> addresses;
        addresses.reserve(prefixes.size());
        for (auto const & prefix : prefixes)
        {
            addresses.emplace_back(Endpoint(std::bit_cast<std::int32_t>(prefix.network_order_address)), prefix.prefix_length);
        }
        map.emplace(StringUtility::Utf8ToUtf16(name), std::move(addresses));
    }
    return ErrorCode::Success();
}

ErrorCode IpUtility::GetIpAddressOnAdapter(
    /* [in] */ std::wstring adapterName,
    decltype(sockaddr::sa_family) addressFamily,
    /* [out] */ std::wstring & ipAddress
   )
{
    std::map<std::wstring, std::vector<IPPrefix>> adapterIpAddressMap;
    auto error = GetIpAddressesPerAdapter(adapterIpAddressMap, true);
    if (!error.IsSuccess())
    {
        return error;
    }

    for (auto const & ipAdapter : adapterIpAddressMap)
    {
        if (StringUtility::Contains(ipAdapter.first, adapterName))
        {
            for (auto const & ip : ipAdapter.second)
            {
                if ((addressFamily == AF_INET && ip.IsIPV4()) ||
                    (addressFamily == AF_INET6 && ip.IsIPV6()))
                {
                    ipAddress = ip.GetAddress().GetIpString();
                    return ErrorCode::Success();
                }
            }
        }
    }

    return ErrorCode::FromWin32Error(opensf::win32::NotFound);
}

ErrorCode IpUtility::GetAdapterAddressOnTheSameNetwork(
    /* [in] */ std::wstring input,
    /* [out] */ std::wstring& output
    )
{
    Common::Endpoint inputEp;
    ErrorCode error = Common::Endpoint::TryParse(input, /*out*/inputEp);
    if (!error.IsSuccess())
    {
        return error;
    }

    typedef std::map<std::wstring, std::vector<IPPrefix>> IpMap;

    IpMap map;
    error = GetIpAddressesPerAdapter(map);
    if (!error.IsSuccess())
    {
        return error;
    }

    for (IpMap::iterator it = map.begin(); it != map.end(); ++it)
    {
        const std::vector<IPPrefix> & ipAddresses = it->second;

        for (int i = 0; i < ipAddresses.size(); i++)
        {
            const IPPrefix& ip = ipAddresses[i];
            if (inputEp.EqualPrefix(ip.GetAddress(), ip.GetPrefixLength()))
            {
                output = ip.GetAddress().GetIpString();
                return ErrorCode::Success();
            }
        }
    }

    return ErrorCode::FromWin32Error(opensf::win32::NotFound);
}

ErrorCode IpUtility::GetGatewaysPerAdapter(
    /* [out] */ std::map<std::wstring, std::vector<std::wstring>> &map
    )
{
    return CopyAdapterAddresses(opensf::os::ipv4_gateways_by_adapter(), map);
}

ErrorCode IpUtility::GetFirstNonLoopbackAddress(
    std::map<std::wstring, std::vector<Common::IPPrefix>> addressesPerAdapter,
    /* [out] */ std::wstring & nonLoopbackIp)
{
    std::wregex loopbackaddrIPv4(L"(127.0.0.)(.*)", std::regex::ECMAScript);
    std::wregex loopbackaddrIPv6(L"(0000:0000:0000:0000:0000:0000:0000)(.*)", std::regex::ECMAScript);

    for (std::map<std::wstring, std::vector<Common::IPPrefix>>::const_iterator it = addressesPerAdapter.begin(); it != addressesPerAdapter.end(); ++it)
    {
        for (std::vector<Common::IPPrefix>::const_iterator iit = it->second.begin(); iit != it->second.end(); ++iit)
        {
            auto address = iit->GetAddress().GetIpString();
            if (!regex_match(address, loopbackaddrIPv4) && !regex_match(address, loopbackaddrIPv6))
            {
                nonLoopbackIp = address;
                return ErrorCodeValue::Success;
            }
        }
    }

    return ErrorCodeValue::NotFound;
}
