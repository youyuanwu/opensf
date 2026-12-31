// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "TestCommon.h"

import std;
import boost.ut;
import opensf.common.tracing;
import opensf.transport.endpoints;

using boost::ut::expect;
using boost::ut::fatal;

namespace TransportUnitTest
{
    using namespace Transport;
    using namespace Common;

    Common::StringLiteral const TraceType("TcpUtilityTests");
    namespace TcpUtilityTests
    {

    static void IsLocalEndpoint()
    {
        {
            Endpoint endpoint(L"127.0.0.1");
            Trace.WriteInfo(TraceType, "{0}", endpoint);
            expect(TcpTransportUtility::IsLocalEndpoint(endpoint)) << fatal;
        }

        {
            Endpoint endpoint(L"127.0.0.1", 1234);
            Trace.WriteInfo(TraceType, "{0}", endpoint);
            expect(TcpTransportUtility::IsLocalEndpoint(endpoint)) << fatal;
        }

        {
            Endpoint endpoint(L"::1");
            Trace.WriteInfo(TraceType, "{0}", endpoint);
            expect(TcpTransportUtility::IsLocalEndpoint(endpoint)) << fatal;
        }

        {
            Endpoint endpoint(L"::1", 1234);
            Trace.WriteInfo(TraceType, "{0}", endpoint);
            expect(TcpTransportUtility::IsLocalEndpoint(endpoint)) << fatal;
        }

        {
            std::vector<Endpoint> addressesFromDns;
            auto error = TcpTransportUtility::ResolveToAddresses(L"", ResolveOptions::Unspecified, addressesFromDns);
            expect(error.IsSuccess()) << fatal;

            for (auto const & iter : addressesFromDns)
            {
                Trace.WriteInfo(TraceType, "current endpoint: {0}", iter);
                expect(TcpTransportUtility::IsLocalEndpoint(iter)) << fatal;
            }
        }

        {
            Endpoint endpoint(L"255.255.255.255");
            Trace.WriteInfo(TraceType, "{0}", endpoint);
            expect(!(TcpTransportUtility::IsLocalEndpoint(endpoint))) << fatal;
        }
    }

    static void ResolveHostNameAddress()
    {
        // resolve host names
        std::wstring input = L"localhost:1234";
        std::vector<Endpoint> output;
        auto retval = TcpTransportUtility::TryResolveHostNameAddress(input, ResolveOptions::Unspecified, output);
        expect(retval.IsSuccess()) << fatal;
        for (auto iter = output.cbegin(); iter != output.cend(); ++ iter)
        {
            Trace.WriteInfo(TraceType, "{0} -> {1}", input, *iter);
        }
        expect(!(output.empty())) << fatal;

        std::wstring thisHost;
        expect(TcpTransportUtility::GetLocalFqdn(thisHost).IsSuccess()) << fatal;
        thisHost += L":1234";
        Trace.WriteInfo(TraceType, "input address string with local hostname: {0}", thisHost);
        retval = TcpTransportUtility::TryResolveHostNameAddress(thisHost, ResolveOptions::Unspecified, output);
        expect(retval.IsSuccess()) << fatal;
        for (auto iter = output.cbegin(); iter != output.cend(); ++ iter)
        {
            Trace.WriteInfo(TraceType, "{0} -> {1}", thisHost, *iter);
        }
        expect(!(output.empty())) << fatal;

        // negative cases
        input = L"@@@@@@@:1234";
        retval = TcpTransportUtility::TryResolveHostNameAddress(input, ResolveOptions::Unspecified, output);
        expect(!(retval.IsSuccess())) << fatal;

        input = L"localhost:66666";
        retval = TcpTransportUtility::TryResolveHostNameAddress(input, ResolveOptions::Unspecified, output);
        expect(!(retval.IsSuccess())) << fatal;

        input = L"localhost:";
        retval = TcpTransportUtility::TryResolveHostNameAddress(input, ResolveOptions::Unspecified, output);
        expect(!(retval.IsSuccess())) << fatal;

        input = L"localhost";
        retval = TcpTransportUtility::TryResolveHostNameAddress(input, ResolveOptions::Unspecified, output);
        expect(!(retval.IsSuccess())) << fatal;
    }

    static void ResolveIpAddress()
    {
        std::wstring name(L"127.0.0.1");

        std::vector<Endpoint> addresses;
        auto error = TcpTransportUtility::ResolveToAddresses(name, ResolveOptions::Unspecified, addresses);
        expect(error.IsSuccess()) << fatal;
        expect(addresses.size() == 1) << fatal;

        error = TcpTransportUtility::ResolveToAddresses(name, ResolveOptions::IPv4, addresses);
        expect(error.IsSuccess()) << fatal;
        expect(addresses.size() == 1) << fatal;

        std::wstring returnedName;
        addresses[0].GetIpString(returnedName);

        expect(name == returnedName) << fatal;

        error = TcpTransportUtility::ResolveToAddresses(name, ResolveOptions::IPv6, addresses);
        expect(!(error.IsSuccess())) << fatal;
        expect(addresses.size() == 0) << fatal;

        name = (L"::1");
        error = TcpTransportUtility::ResolveToAddresses(name, ResolveOptions::Unspecified, addresses);
        expect(error.IsSuccess()) << fatal;
        expect(addresses.size() == 1) << fatal;

        error = TcpTransportUtility::ResolveToAddresses(name, ResolveOptions::IPv4, addresses);
        expect(!(error.IsSuccess())) << fatal;
        expect(addresses.size() == 0) << fatal;

        error = TcpTransportUtility::ResolveToAddresses(name, ResolveOptions::IPv6, addresses);
        expect(error.IsSuccess()) << fatal;
        expect(addresses.size() == 1) << fatal;

        addresses[0].GetIpString(returnedName);

        expect(name == returnedName) << fatal;
    }

    static void ResolveLocalHost()
    {
        std::wstring name(L"localhost");

        // This should return loopback addresses
        std::vector<Endpoint> addresses;
        auto error = TcpTransportUtility::ResolveToAddresses(name, ResolveOptions::IPv4, addresses);
        expect(error.IsSuccess()) << fatal;
        expect(addresses.size() == 1) << fatal;

        std::wstring returnedName;
        addresses[0].GetIpString(returnedName);

        expect(L"127.0.0.1" == returnedName) << fatal;
    }

    static void ResolveEmptyString()
    {
        std::wstring name(L"");

        std::vector<Endpoint> addresses;
        auto error = TcpTransportUtility::ResolveToAddresses(name, ResolveOptions::Unspecified, addresses);

        // Machine should have at least one address (loopback if disconnected)
        expect(error.IsSuccess()) << fatal;
        expect(addresses.size() >= 1) << fatal;
    }

    static void GetLocalAddresses()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::vector<Endpoint> localAddresses;
        auto error = TcpTransportUtility::GetLocalAddresses(localAddresses);
        expect(error.IsSuccess()) << fatal;

        // Machine should have at least one address
        expect(!(localAddresses.empty())) << fatal;
        Trace.WriteInfo(TraceType, "first local address: {0}, scopeLevel={1}", localAddresses.front(), (unsigned int)localAddresses.front().IpScopeLevel());
        for (unsigned int i = 1; i < localAddresses.size(); ++i)
        {
            Trace.WriteInfo(TraceType, "local address: {0}, scopeLevel={1}", localAddresses[i], (unsigned int)localAddresses[i].IpScopeLevel());
            expect(localAddresses[i - 1].IpScopeLevel() >= localAddresses[i].IpScopeLevel()) << fatal;
        }

        error = TcpTransportUtility::GetLocalAddresses(localAddresses, ResolveOptions::IPv4);
        expect(error.IsSuccess()) << fatal;
        expect(!(localAddresses.empty())) << fatal;
        Trace.WriteInfo(TraceType, "first IPv4 local address: {0}, scopeLevel={1}", localAddresses.front(), (unsigned int)localAddresses.front().IpScopeLevel());
        for (unsigned int i = 1; i < localAddresses.size(); ++i)
        {
            Trace.WriteInfo(TraceType, "local IPv4 address: {0}, scopeLevel={1}", localAddresses[i], (unsigned int)localAddresses[i].IpScopeLevel());
            expect(localAddresses[i - 1].IpScopeLevel() >= localAddresses[i].IpScopeLevel()) << fatal;
        }

        error = TcpTransportUtility::GetLocalAddresses(localAddresses, ResolveOptions::IPv6);
        expect(error.IsSuccess()) << fatal;
        expect(!(localAddresses.empty())) << fatal;
        Trace.WriteInfo(TraceType, "first IPv6 local address: {0}, scopeLevel={1}", localAddresses.front(), (unsigned int)localAddresses.front().IpScopeLevel());
        for (unsigned int i = 1; i < localAddresses.size(); ++i)
        {
            Trace.WriteInfo(TraceType, "local IPv6 address: {0}, scopeLevel={1}", localAddresses[i], (unsigned int)localAddresses[i].IpScopeLevel());
            expect(localAddresses[i - 1].IpScopeLevel() >= localAddresses[i].IpScopeLevel()) << fatal;
        }

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void TryParseEndpointString()
    {
        Endpoint ep;
        auto err = TcpTransportUtility::TryParseEndpointString(L"127.0.0.1:65535", ep);
        expect(err.ReadValue() == ErrorCodeValue::Success) << fatal;
        err = TcpTransportUtility::TryParseEndpointString(L"0.0.0.0:65535", ep);
        expect(err.ReadValue() == ErrorCodeValue::Success) << fatal;
        err = TcpTransportUtility::TryParseEndpointString(L"127.0.0.1:40913/9edf90e2-4c0c-4900-96aa-12a0e90b3ee1-130898382940996284", ep);
        expect(err.ReadValue() == ErrorCodeValue::Success) << fatal;

        err = TcpTransportUtility::TryParseEndpointString(L"127.0.0.1:-1", ep);
        expect(!(err.IsSuccess())) << fatal;

        err =TcpTransportUtility::TryParseEndpointString(L"127.0.0.1:65536", ep);
        expect(!(err.IsSuccess())) << fatal;

        err = TcpTransportUtility::TryParseEndpointString(L"127.0.0.1::65535", ep);
        expect(!(err.IsSuccess())) << fatal;

        err = TcpTransportUtility::TryParseEndpointString(L"127.0.0.1:", ep);
        expect(!(err.IsSuccess())) << fatal;

        err = TcpTransportUtility::TryParseEndpointString(L"127.0.0.1", ep);
        expect(!(err.IsSuccess())) << fatal;

        std::wstring thisHost;
        expect(TcpTransportUtility::GetLocalFqdn(thisHost).IsSuccess()) << fatal;
        auto addrString = thisHost + L":1234";
        Trace.WriteInfo(TraceType, "input address string with local hostname: {0}", addrString);
        err = TcpTransportUtility::TryParseEndpointString(addrString, ep);
        expect(!(err.IsSuccess())) << fatal;
 
    }

    static void IsValidEndpointString()
    {
        expect(TcpTransportUtility::IsValidEndpointString(L"127.0.0.1:65535")) << fatal;
        expect(TcpTransportUtility::IsValidEndpointString(L"0.0.0.0:65535")) << fatal;
        expect(TcpTransportUtility::IsValidEndpointString(L"127.0.0.1:40913/9edf90e2-4c0c-4900-96aa-12a0e90b3ee1-130898382940996284")) << fatal;

        expect(!(TcpTransportUtility::IsValidEndpointString(L"127.0.0.1:-1"))) << fatal;
        expect(!(TcpTransportUtility::IsValidEndpointString(L"127.0.0.1:65536"))) << fatal;
        expect(!(TcpTransportUtility::IsValidEndpointString(L"127.0.0.1::65535"))) << fatal;
        expect(!(TcpTransportUtility::IsValidEndpointString(L"127.0.0.1:"))) << fatal;
        expect(!(TcpTransportUtility::IsValidEndpointString(L"127.0.0.1"))) << fatal;
    }

    static const boost::ut::suite<"TcpUtilityTests"> tests = []
    {
        using boost::ut::operator""_test;
        "TcpUtilityTests/IsLocalEndpoint"_test = IsLocalEndpoint;
        "TcpUtilityTests/ResolveHostNameAddress"_test = ResolveHostNameAddress;
        "TcpUtilityTests/ResolveIpAddress"_test = ResolveIpAddress;
        "TcpUtilityTests/ResolveLocalHost"_test = ResolveLocalHost;
        "TcpUtilityTests/ResolveEmptyString"_test = ResolveEmptyString;
        "TcpUtilityTests/GetLocalAddresses"_test = GetLocalAddresses;
        "TcpUtilityTests/TryParseEndpointString"_test = TryParseEndpointString;
        "TcpUtilityTests/IsValidEndpointString"_test = IsValidEndpointString;
    };
    }
}
