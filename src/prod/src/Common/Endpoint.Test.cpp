// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Endpoint.h"
import opensf.win32.errors;
#if defined(PLATFORM_UNIX)
import opensf.win32.records;
#endif
#include "Common/IpAddressPrefix.h"
#include "Common/Socket.h"
#include "Common/StringLiteral.h"
#include "Common/TestPortHelper.h"

import std;
import boost.ut;
import opensf.common.tracing;
import opensf.os.error;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;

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
        std::wstring ip = L"10.0.0.1";
        Endpoint e(L"10.0.0.1");
        std::wstring smbName = e.AsSmbServerName();
        Trace.WriteInfo(TraceType, "SmbNameIpV4(1): {0}", smbName);
        expect(smbName == wformatString("\\\\{0}", ip)) << fatal;
    }

    {
        std::wstring ip = L"10.0.0.1";
        Endpoint e(L"10.0.0.1", 1234);
        std::wstring smbName = e.AsSmbServerName();
        Trace.WriteInfo(TraceType, "SmbNameIpV4(2): {0}", smbName);
        expect(smbName == wformatString("\\\\{0}", ip)) << fatal;
    }
}

static void SmbNameIpV6()
{
    {
        std::wstring ip = L"fe80::20d:56ff:fec6:131b";
        Endpoint e(L"fe80::20d:56ff:fec6:131b");
        std::wstring smbName = e.AsSmbServerName();
        Trace.WriteInfo(TraceType, "SmbNameIpV6(1): {0}", smbName);
        expect(smbName == wformatString("\\\\[{0}]", ip)) << fatal;
    }

    {
        std::wstring ip = L"fe80::20d:56ff:fec6:131b";
        Endpoint e(L"fe80::20d:56ff:fec6:131b", 1234);
        std::wstring smbName = e.AsSmbServerName();
        Trace.WriteInfo(TraceType, "SmbNameIpV6(2): {0}", smbName);
        expect(smbName == wformatString("\\\\[{0}]", ip)) << fatal;
    }
}

static void ToStringTestFunc(const std::wstring & ip, std::uint16_t port)
{
    Endpoint e(ip, port);
    std::wstring s = e.ToString();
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

    Endpoint highBit(L"138.0.0.1", 1234);
    expect(a.EqualPrefix(highBit, 0)) << fatal;
    expect(!a.EqualPrefix(highBit, 1)) << fatal;
    expect(a.LessPrefix(highBit, 1)) << fatal;
    expect(a.EqualPrefix(d, 32)) << fatal;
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
    SOCKET_ADDRESS record{reinterpret_cast<sockaddr *>(&linkLocal), sizeof(linkLocal)};
    linkLocal.sin6_port = htons(65535);
    linkLocal.sin6_scope_id = 0xffffffffu;
    Endpoint copy(record);
    linkLocal = {};
    expect(copy.EqualAddress(endpoint)) << fatal;
    expect(copy.Port == 65535 && copy.ScopeId == 0xffffffffu) << fatal;
    sockaddr unspecified{};
    expect(Endpoint(unspecified) == Endpoint()) << fatal;
}

static void AddressConversion()
{
    Endpoint ep(L"192.0.2.1", 0x1234);
    expect(ep.as_sockaddr_in()->sin_addr.s_addr == htonl(0xc0000201)) << fatal;
    expect(ep.as_sockaddr_in()->sin_port == htons(0x1234)) << fatal;
    wchar_t ip[INET_ADDRSTRLEN];
    ep.GetIpString(ip, INET_ADDRSTRLEN);
    expect(std::wstring_view(ip) == L"192.0.2.1") << fatal;

    expect(Endpoint::TryParse(L"fe80::1", ep).IsSuccess()) << fatal;
    ep.ScopeId = 7;
    expect(ep.ToString() == L"[fe80::1]:0") << fatal;
    expect(ep == Endpoint(L"fe80::1")) << fatal;
    expect(EndpointHash{}(ep) == EndpointHash{}(Endpoint(L"fe80::1"))) << fatal;
    expect(ep.ScopeId == 7) << fatal;
    expect(Endpoint(L"::1").IsLoopback()) << fatal;
    expect(!Endpoint(L"::ffff:127.0.0.1").IsLoopback()) << fatal;

    for (auto input : {L"fe80::1%7", L"fe80::1%0", L"[::1]", L"127.0.0.1:80"})
    {
        expect(Endpoint::TryParse(input, ep).IsWin32Error(opensf::win32::SocketInvalidArgument)) << fatal;
        expect(ep.AddressFamily == AddressFamily::Unspecified) << fatal;
    }
}

static void BareAddressText()
{
    Endpoint ep(L"2001:0DB8:0:0:0:0:0:1", 65535);
    ep.ScopeId = 13;
    expect(ep.ToString() == L"[2001:db8::1]:65535");
    wchar_t buffer[13]{};
    buffer[11] = buffer[12] = L'!';
    ep.GetIpString(buffer, 12);
    expect(std::wstring_view(buffer, 11) == L"2001:db8::1");
    expect(buffer[11] == L'\0' && buffer[12] == L'!');

    for (auto const & text : std::vector<std::wstring>{
        L"", L"127.1", L"010.0.0.1", L" 127.0.0.1", L"[::1]:80", L"fe80::1%eth0",
        L"127.0.0.\u0131", std::wstring(L"127.0.0.1\0:80", 13), std::wstring(1, 0xd800)})
    {
        auto error = Endpoint::TryParse(text, ep);
        auto const lastError = opensf::os::last_error();
        expect(error.IsWin32Error(opensf::win32::SocketInvalidArgument));
        expect(lastError == opensf::win32::SocketInvalidArgument);
        expect(ep.AddressFamily == AddressFamily::Unspecified && ep.Port == 0);
    }

    expect(Endpoint::TryParse(L"ffff:ffff:ffff:ffff:ffff:ffff:255.255.255.255", ep).IsSuccess()) << fatal;
    expect(ep == Endpoint(L"ffff:ffff:ffff:ffff:ffff:ffff:ffff:ffff"));
    expect(ep.ScopeId == 0);
}

static void TunnelPrefixes()
{
    expect(Endpoint(L"2002:c000:201::1").Is6to4()) << fatal;
    expect(!Endpoint(L"220::1").Is6to4()) << fatal;
    expect(Endpoint(L"fe80::5efe:192.0.2.1").IsISATAP()) << fatal;
    expect(Endpoint(L"2001:db8::200:5efe:192.0.2.1").IsISATAP()) << fatal;
    expect(!Endpoint(L"fe80::5efe:0:0:1").IsISATAP()) << fatal;

    IPPrefix v4(Endpoint(L"192.0.2.0"), 24);
    IPPrefix isatap(Endpoint(L"2001:db8::"), 64);
    isatap.AdjustFixedPrefixForTunnel(Endpoint(L"2001:db8::200:5efe:192.0.2.1"), v4);
    expect(isatap.GetAddress() == Endpoint(L"2001:db8::200:5efe:192.0.2.0")) << fatal;
    expect(isatap.GetPrefixLength() == 120) << fatal;

    IPPrefix sixToFour(Endpoint(L"2002::"), 16);
    sixToFour.AdjustFixedPrefixForTunnel(Endpoint(L"2002:c000:201::1"), v4);
    expect(sixToFour.GetAddress() == Endpoint(L"2002:c000:200::")) << fatal;
}

static void SocketOwnership()
{
    Socket owner;
    expect(owner.Open(SocketType::Udp).IsSuccess()) << fatal;
    expect(owner.Bind(Endpoint(L"127.0.0.1")).IsSuccess()) << fatal;
    auto bound = owner.GetLocalEP();
    expect(bound.Port != 0) << fatal;

    Socket replacement;
    expect(replacement.Open(SocketType::Udp).IsSuccess()) << fatal;
    owner.swap(std::move(replacement));
    expect(replacement.closed()) << fatal;
    expect(owner.Bind(bound).IsSuccess()) << fatal;

    Socket adopted(owner.DetachHandle());
    expect(owner.closed()) << fatal;
    expect(adopted.GetLocalEP() == bound) << fatal;
    auto handle = adopted.TakeHandle();
    expect(adopted.closed()) << fatal;
    owner = Socket(std::move(handle));
    expect(handle.get() == Socket::InvalidHandle) << fatal;
    expect(!owner.Open(SocketType::Tcp, AddressFamily::Unknown).IsSuccess()) << fatal;
    expect(owner.GetLocalEP() == bound) << fatal;
    expect(owner.Open(SocketType::Udp).IsSuccess()) << fatal;
    expect(owner.Bind(bound).IsSuccess()) << fatal;
}

static void ClosedSocketAddress()
{
    Socket socket;
    Endpoint endpoint;
    auto failure = Endpoint::GetSockName(socket, endpoint);
    expect(!failure.IsSuccess()) << fatal;
    try
    {
        socket.GetLocalEP();
        expect(false) << "GetLocalEP should throw for a closed socket";
    }
    catch (std::system_error const & error)
    {
        expect(failure.IsWin32Error(error.code().value()));
        expect(error.code() == opensf::os::windows_error_code(error.code().value()));
    }
}

static void SocketShutdownFailure()
{
    Socket socket;
    expect(socket.Open(SocketType::Tcp).IsSuccess()) << fatal;
    auto handle = socket.GetHandle();
    expect(!socket.Close(SocketShutdown::Both).IsSuccess()) << fatal;
    expect(socket.GetHandle() == handle && socket.SetNonBlocking().IsSuccess()) << fatal;
    expect(socket.Close(SocketShutdown::None).IsSuccess() && socket.closed()) << fatal;
    expect(socket.Close(SocketShutdown::Both).IsSuccess()) << fatal;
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
    expect(e.EqualAddress(Endpoint(L"fe80::d0:b7ff:fe82:42b6"))) << fatal;
    expect(e.Port == 3343) << fatal;
    expect(e.ScopeId == 13) << fatal;
    expect(e.IsLinkLocal()) << fatal;
    expect(e.IsIPV6()) << fatal;
    expect(e.AddressLength == sizeof( sockaddr_in6 )) << fatal;
};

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
    "EndpointTests/AddressConversion"_test = AddressConversion;
    "EndpointTests/BareAddressText"_test = BareAddressText;
    "EndpointTests/TunnelPrefixes"_test = TunnelPrefixes;
    "EndpointTests/SocketOwnership"_test = SocketOwnership;
    "EndpointTests/ClosedSocketAddress"_test = ClosedSocketAddress;
    "EndpointTests/SocketShutdownFailure"_test = SocketShutdownFailure;
    "EndpointTests/SmokeTest"_test = SmokeTest;
    "EndpointTests/SockaddrConstructor"_test = SockaddrConstructor;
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
