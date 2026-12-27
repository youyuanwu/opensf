// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/IpUtility.h"
#include "Common/Endpoint.h"
#include "Common/ErrorCode.h"
#include "Common/IpAddressPrefix.h"
#include "Common/StringLiteral.h"

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace std;

Common::StringLiteral const TraceType("IpUtilityTest");

namespace IpUtilityTest
{

static void GetDnsServersTest()
{
    std::vector<std::wstring> dnsServers;
    ErrorCode error = IpUtility::GetDnsServers(/*out*/dnsServers);
    expect(error.IsSuccess()) << fatal;

    Trace.WriteInfo(TraceType, "GetDnsServers {0}", dnsServers);

    for (int i = 0; i < dnsServers.size(); i++)
    {
        const std::wstring & address = dnsServers[i];

        Common::Endpoint ep(address);

        // Validate this is ipv4 address
        expect(ep.IsIPV4()) << fatal;
    }
}

static void GetDnsServersPerAdapterTest()
{
#if !defined(PLATFORM_UNIX)
    typedef std::map<std::wstring, std::vector<std::wstring>> IpMap;

    IpMap map;
    ErrorCode error = IpUtility::GetDnsServersPerAdapter(/*out*/map);
    expect(error.IsSuccess()) << fatal;

    Trace.WriteInfo(TraceType, "GetDnsServersPerAdapter {0}", map);

    for (IpMap::iterator it = map.begin(); it != map.end(); ++it)
    {
        const std::wstring & adapterName = it->first;
        const std::vector<std::wstring> & dnsAddresses = it->second;

        expect(!adapterName.empty()) << fatal;
        expect(!dnsAddresses.empty()) << fatal;

        for (int i = 0; i < dnsAddresses.size(); i++)
        {
            const std::wstring & address = dnsAddresses[i];

            Common::Endpoint ep(address);
            // Validate this is ipv4 address
            expect(ep.IsIPV4()) << fatal;
        }
    }
#endif
}

static void GetIpAddressesPerAdapterTest()
{
    typedef std::map<std::wstring, std::vector<Common::IPPrefix>> IpMap;

    IpMap map;
    ErrorCode error = IpUtility::GetIpAddressesPerAdapter(/*out*/map);
    expect(error.IsSuccess()) << fatal;

    Trace.WriteInfo(TraceType, "GetIpAddressesPerAdapter {0}", map);

    for (IpMap::iterator it = map.begin(); it != map.end(); ++it)
    {
        const std::wstring & adapterName = it->first;
        const std::vector<Common::IPPrefix> & ipAddresses = it->second;

        expect(!adapterName.empty()) << fatal;
        expect(!ipAddresses.empty()) << fatal;

        for (int i = 0; i < ipAddresses.size(); i++)
        {
            const Common::IPPrefix & prefix = ipAddresses[i];

            expect(prefix.IsIPV4()) << fatal;
        }
    }
}

static void GetAdapterAddressOnTheSameNetworkTest()
{
    typedef std::map<std::wstring, std::vector<Common::IPPrefix>> IpMap;

    IpMap map;
    IpUtility::GetIpAddressesPerAdapter(/*out*/map);
    for (IpMap::iterator it = map.begin(); it != map.end(); ++it)
    {
        const std::wstring & adapterName = it->first;
        const std::vector<Common::IPPrefix> & ipAddresses = it->second;
        for (int i = 0; i < ipAddresses.size(); i++)
        {
            std::wstring outputIp;
            const Common::IPPrefix & prefix = ipAddresses[i];
            ErrorCode error = IpUtility::GetAdapterAddressOnTheSameNetwork(prefix.GetAddress().GetIpString(), /*out*/outputIp);

            Trace.WriteInfo(TraceType,
                "GetAdapterAddressOnTheSameNetwork adapter {0} IPPrefix {1} => Output {2}, error {3}",
                adapterName, prefix, outputIp, error);

            expect(error.IsSuccess()) << fatal;
        }

    }
}

static const boost::ut::suite<"IpUtilityTest"> tests = []
{
    using boost::ut::operator""_test;
    "IpUtilityTest/GetDnsServersTest"_test = GetDnsServersTest;
    "IpUtilityTest/GetDnsServersPerAdapterTest"_test = GetDnsServersPerAdapterTest;
    "IpUtilityTest/GetIpAddressesPerAdapterTest"_test = GetIpAddressesPerAdapterTest;
    "IpUtilityTest/GetAdapterAddressOnTheSameNetworkTest"_test = GetAdapterAddressOnTheSameNetworkTest;
};
}
