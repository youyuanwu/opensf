// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Endpoint.h"
#include <netinet/in.h>
#include <sys/socket.h>
#include <ws2ipdef.h>
#include "Common/StringLiteral.h"
#include "Common/TestPortHelper.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace std;

StringLiteral const TraceType("EndpointTest");

namespace EndpointTests
{

static void LoopbackTest()
{
    Endpoint e1(L"127.0.0.1");
    expect(e1.IsLoopback()) << fatal;

    Endpoint e2(L"127.0.1.1");
    expect(e2.IsLoopback()) << fatal;

    Endpoint e3(L"127.255.255.255");
    expect(e3.IsLoopback()) << fatal;

    Endpoint e4(L"128.0.0.1");
    expect(!e4.IsLoopback()) << fatal;

    Endpoint e5(L"1.0.0.127");
    expect(!e5.IsLoopback()) << fatal;

    Endpoint e6(L"1.1.1.1");
    expect(!e6.IsLoopback()) << fatal;

    Endpoint e7(L"10.0.0.1");
    expect(!e7.IsLoopback()) << fatal;

    Endpoint e8(L"0.0.0.0");
    expect(!e8.IsLoopback()) << fatal;
}

static void SmbNameIpV4()
{
    {
        wstring ip = L"10.0.0.1";
        Endpoint e(L"10.0.0.1");
        wstring smbName = e.AsSmbServerName();
        Trace.WriteInfo(TraceType, "SmbNameIpV4(1): {0}", smbName);
        expect(smbName == wformatString("\\\\{0}", ip)) << fatal;
    }

    {
        wstring ip = L"10.0.0.1";
        Endpoint e(L"10.0.0.1", 1234);
        wstring smbName = e.AsSmbServerName();
        Trace.WriteInfo(TraceType, "SmbNameIpV4(2): {0}", smbName);
        expect(smbName == wformatString("\\\\{0}", ip)) << fatal;
    }
}

static void SmbNameIpV6()
{
    {
        wstring ip = L"fe80::20d:56ff:fec6:131b";
        Endpoint e(L"fe80::20d:56ff:fec6:131b");
        wstring smbName = e.AsSmbServerName();
        Trace.WriteInfo(TraceType, "SmbNameIpV6(1): {0}", smbName);
        expect(smbName == wformatString("\\\\[{0}]", ip)) << fatal;
    }

    {
        wstring ip = L"fe80::20d:56ff:fec6:131b";
        Endpoint e(L"fe80::20d:56ff:fec6:131b", 1234);
        wstring smbName = e.AsSmbServerName();
        Trace.WriteInfo(TraceType, "SmbNameIpV6(2): {0}", smbName);
        expect(smbName == wformatString("\\\\[{0}]", ip)) << fatal;
    }
}

static void ToStringTestFunc(const wstring & ip, unsigned short port)
{
    Endpoint e(ip, port);
    wstring s = e.ToString();
    Trace.WriteInfo(TraceType, "ConversionTest: ip = {0}, port = {1}, ToString = {2}", ip, port, s);
    if (e.IsIPv4())
    {
        expect(s == wformatString("{0}:{1}", ip, port)) << fatal;
    }
    else
    {
        expect(s == wformatString("[{0}]:{1}", ip, port)) << fatal;
    }
}

static void ToStringTestIpV4()
{
    ToStringTestFunc(L"10.0.0.1", 1234);
    ToStringTestFunc(L"10.0.0.1", 0);
}

static void ToStringTestIpV6()
{
    ToStringTestFunc(L"fe80::20d:56ff:fec6:131b", 2345);
    ToStringTestFunc(L"fe80::20d:56ff:fec6:131b", 0);
}

static void GetPortsInUse()
{
    auto ports = TestPortHelper::GetPortsInUse();
    for(auto const & port : ports)
    {
        Trace.WriteInfo(TraceType, "port 0x{0:x} is in use", port);
    }

    expect(!ports.empty()) << fatal;
}

static void Comparisons()
{
    Endpoint a(L"10.0.0.1", 1234);
    Endpoint b(L"10.0.0.2", 1234);
    expect(!(a == b)) << fatal;

    Endpoint c(L"10.0.0.1", 1234);
    expect(a == c) << fatal;
    expect(!(b == c)) << fatal;

    Endpoint d(L"10.0.0.1", 999);
    expect(!(d == a)) << fatal;
    expect(d != a) << fatal;

    expect(a.EqualPrefix( b, 24 )) << fatal;
    expect(a.EqualPrefix( b, 30 )) << fatal;
    expect(!(a.EqualPrefix( b, 31 ))) << fatal;
}

static void IPv6Comparisons()
{
    Endpoint a(L"fe80::20d:56ff:fec6:131b", 1234 );
    Endpoint b(L"fe80::20d:56ff:fec6:131a", 1234 );
    expect(a != b) << fatal;
    expect(a.EqualPrefix( b, 126 )) << fatal;
    expect(a.EqualPrefix( b, 0 )) << fatal;
    expect(a.EqualPrefix( b, 127 )) << fatal;
    expect(!(a.EqualPrefix( b, 128 ))) << fatal;

    // Differ in the 126th bit
    Endpoint c(L"fe80::20d:56ff:fec6:131f", 1234 );
    expect(!(a.EqualPrefix( c, 126 ))) << fatal;
    expect(a.EqualPrefix( c, 125 )) << fatal;

    expect(b.LessPrefix( a, 128 )) << fatal;
    expect(a.LessPrefix( c, 128 )) << fatal;
    expect(!(a.LessPrefix( c, 120 ))) << fatal;
}

static void ConstConstructors()
{
    sockaddr_in6 linkLocal{};
    linkLocal.sin6_family = AF_INET6;
    linkLocal.sin6_addr.s6_addr[0] = 0xfe;
    linkLocal.sin6_addr.s6_addr[1] = 0x80;
    Endpoint endpoint(*reinterpret_cast<sockaddr const *>(&linkLocal));
    expect(endpoint.EqualAddress(Endpoint(L"fe80::"))) << fatal;
}

static void SmokeTest()
{
    Common::Endpoint address(std::wstring(L"FE80::1:2:3:4"));
    Trace.WriteNoise(TraceType, "{0}", address);

    Common::Endpoint address2(L"FE80::1:2:3:4");
    expect(address == address2) << fatal;

    expect(address.IsLinkLocal()) << fatal;
    expect(address.IsIPV6()) << fatal;
    expect(!(address.IsIPV4())) << fatal;


    Common::Endpoint address5(L"FE80::1:2:3:4:5");
    expect(address5.IsLinkLocal()) << fatal;
    expect(!(address5.IsSiteLocal())) << fatal;

    Common::Endpoint address3(std::wstring(L"127.128.129.130"));
    Trace.WriteNoise(TraceType, "{0}", address3);

    Common::Endpoint address4(L"127.128.129.130");
    expect(address3 == address4) << fatal;

    expect(address3.IsIPV4()) << fatal;
    expect(!(address3.IsIPV6())) << fatal;
    expect(!(address3.IsLinkLocal())) << fatal;

    Common::Endpoint address6(L"169.254.0.0");
    expect(address6.IsLinkLocal()) << fatal;

    Common::Endpoint address7(L"10.11.10.23");
    expect(address7.IsSiteLocal()) << fatal;

    Common::Endpoint address8(L"192.168.0.1");
    expect(address8.IsSiteLocal()) << fatal;

    Common::Endpoint address9(L"172.32.254.254");
    expect(!(address9.IsSiteLocal())) << fatal;
    Common::Endpoint address10(L"172.31.0.0");
    expect(address10.IsSiteLocal()) << fatal;

    Common::Endpoint address11(L"fec0::f090:20b:dbff:fe44:ebda");
    expect(!(address11.IsLinkLocal())) << fatal;
    expect(address11.IsSiteLocal()) << fatal;

    Common::Endpoint address12(L"fec0::f70f:0:5efe:157.56.48.15");
    expect(!(address12.IsLinkLocal())) << fatal;
    expect(address12.IsSiteLocal()) << fatal;

}

#ifndef PLATFORM_UNIX
static void SockaddrConstructor()
{
    sockaddr_in6 in6Addr = { AF_INET6,
        htons(3343),
        0,
    { 0xfe,
    0x80,
    0,0,0,0,0,0,
    0x00,
    0xd0,
    0xb7,
    0xff,
    0xfe,
    0x82,
    0x42,
    0xb6 },
    13 };
    Endpoint e( * reinterpret_cast<sockaddr*>( &in6Addr ) );
    expect(e.EqualAddress( Endpoint( L"fe80::d0:b7ff:fe82:42b6%13",
        3343 ) )) << fatal;
    expect(e.Port == 3343) << fatal;
    expect(e.ScopeId == 13) << fatal;
    expect(e.IsLinkLocal()) << fatal;
    expect(e.IsIPV6()) << fatal;
    expect(e.AddressLength == sizeof( sockaddr_in6 )) << fatal;
};
#endif

static const boost::ut::suite<"EndpointTests"> tests = []
{
    using boost::ut::operator""_test;
    "EndpointTests/LoopbackTest"_test = LoopbackTest;
    "EndpointTests/SmbNameIpV4"_test = SmbNameIpV4;
    "EndpointTests/SmbNameIpV6"_test = SmbNameIpV6;
    "EndpointTests/ToStringTestIpV4"_test = ToStringTestIpV4;
    "EndpointTests/ToStringTestIpV6"_test = ToStringTestIpV6;
    "EndpointTests/GetPortsInUse"_test = GetPortsInUse;
    "EndpointTests/Comparisons"_test = Comparisons;
    "EndpointTests/IPv6Comparisons"_test = IPv6Comparisons;
    "EndpointTests/ConstConstructors"_test = ConstConstructors;
    "EndpointTests/SmokeTest"_test = SmokeTest;
#ifndef PLATFORM_UNIX
    "EndpointTests/SockaddrConstructor"_test = SockaddrConstructor;
#endif
};
}

#if 0 // move to IpPrefix.Test.cpp
void TestEndpoints::GeneratePrefixFromAddress()
{
    {
        IPPrefix prefix( Endpoint( L"FE80::1:2:3:4" ), 112 );

        prefix.ZeroNonPrefixBits();

        expect(prefix.GetAddress() == Endpoint( L"FE80::1:2:3:0" )) << fatal;
    }

    {
        IPPrefix prefix1( Endpoint( L"172.24.1.2" ), 10 );

        expect(!(prefix1.GetAddress() == Endpoint( L"172.0.0.0" ))) << fatal;

        prefix1.ZeroNonPrefixBits();

        expect(prefix1.GetAddress() == Endpoint( L"172.0.0.0" )) << fatal;
    }

    {
        IPPrefix prefix2( Endpoint( L"FE80::1:2:3:4" ), 128 );

        prefix2.ZeroNonPrefixBits();

        expect(prefix2.GetAddress() == Endpoint( L"fe80::1:2:3:4" )) << fatal;
    }

    {
        IPPrefix prefix3( Endpoint( L"FE80::1:2:3:4" ), 0 );

        prefix3.ZeroNonPrefixBits();

        expect(prefix3.GetAddress() == Endpoint( L"::" )) << fatal;
    }

    {
        IPPrefix prefix4( Endpoint( L"FE80::1:2:3:4" ), 110 );

        prefix4.ZeroNonPrefixBits();

        expect(prefix4.GetAddress() == Endpoint( L"fe80::1:2:0:0" )) << fatal;
    }
}
#endif
