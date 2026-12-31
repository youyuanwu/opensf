// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <ifaddrs.h>
#include <netdb.h>
#include <unistd.h>
#include "Transport/ComponentImports.h"
#include "Transport/DatagramDeclarations.h"
#include "Transport/Constants.h"
#include "Transport/TransportConfig.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.transport.endpoints;

using namespace Transport;
using namespace Common;
using namespace std;

namespace Transport
{
    namespace ResolveOptions
    {
            bool TryParse(wstring const & input, Enum & result)
        {
            if (StringUtility::AreEqualCaseInsensitive(input, L"unspecified"))
            {
                result = Enum::Unspecified;
                return true;
            }

            if (StringUtility::AreEqualCaseInsensitive(input, L"ipv4"))
            {
                result = Enum::IPv4;
                return true;
            }

            if (StringUtility::AreEqualCaseInsensitive(input, L"ipv6"))
            {
                result = Enum::IPv6;
                return true;
            }

            return false;
        }

        void WriteToTextWriter(Common::TextWriter & w, Enum const & e)
        {
            switch (e)
            {
            case Unspecified: w << L"Unspecified"; return;
            case IPv4: w << L"IPv4"; return;
            case IPv6: w << L"IPv6"; return;
            }

            w << "ResolveOptions(" << static_cast<int>(e) << ')';
        }
    }

#ifdef PLATFORM_UNIX
    using AddressInfo = addrinfo;
    constexpr auto FreeAddresses = &::freeaddrinfo;
#else
    using AddressInfo = ADDRINFOW;
    constexpr auto FreeAddresses = &::FreeAddrInfoW;
#endif

    struct AddrInfoDeleter
    {
        void operator()(AddressInfo * ptr) const
        {
            FreeAddresses(ptr);
        }
    };

    using AddressList = unique_ptr<AddressInfo, AddrInfoDeleter>;

    static ErrorCode ResolveHost(wstring const & host, AddressInfo const & hints, AddressList & addresses)
    {
        AddressInfo * result = nullptr;
#ifdef PLATFORM_UNIX
        // An empty SF host denotes this machine, not the loopback or wildcard address.
        char localHost[NI_MAXHOST];
        if (host.empty() && ::gethostname(localHost, sizeof(localHost)) != 0)
        {
            return ErrorCode::FromErrno();
        }
        auto name = host.empty() ? string(localHost) : StringUtility::Utf16ToUtf8(host);
        int error = ::getaddrinfo(name.c_str(), nullptr, &hints, &result);
        if (error == EAI_SYSTEM) return ErrorCode::FromErrno();
#else
        int error = ::GetAddrInfoW(host.c_str(), nullptr, &hints, &result);
#endif
        if (error != 0)
        {
            TcpTransportUtility::WriteError(Constants::TcpTrace, "Address lookup for '{0}' failed: {1}", host, error);
            return ErrorCode::FromWin32Error(error);
        }

        addresses.reset(result);
        return ErrorCode::Success();
    }
}

bool TcpTransportUtility::IsLoopbackAddress(wstring const & address)
{
    Endpoint endpoint;
    if (TcpTransportUtility::TryParseEndpointString(address, endpoint).IsSuccess())
    {
        return endpoint.IsLoopback();
    }

    const wstring localhost = L"localhost:";
    return StringUtility::StartsWithCaseInsensitive(address, localhost);
}

ErrorCode TcpTransportUtility::GetLocalFqdn(std::wstring & hostname)
{
    AddressInfo hint = {};
    hint.ai_flags = AI_CANONNAME;

    AddressList results;
    auto error = ResolveHost(L"", hint, results);
    if (!error.IsSuccess()) return error;

    for (auto ptr = results.get(); ptr; ptr = ptr->ai_next)
    {
        if (ptr->ai_canonname)
        {
#ifdef PLATFORM_UNIX
            StringUtility::Utf8ToUtf16(ptr->ai_canonname, hostname);
#else
            hostname = wstring(ptr->ai_canonname);
#endif
            return ErrorCodeValue::Success;
        }
    }

    hostname.clear();
    return ErrorCodeValue::OperationFailed;
}

bool TcpTransportUtility::TryParseHostNameAddress(
    wstring const & hostnameAddress,
    /* [out] */ wstring & hostnameResult,
    /* [out] */ std::uint16_t & portResult)
{
    size_t delimiterOffset = hostnameAddress.find(L":");
    if (delimiterOffset == wstring::npos)
    {
        WriteError(
            Constants::TcpTrace,
            "TryParseHostNameAddress: cannot find port in address string '{0}'",
            hostnameAddress);
        return false;
    }

    wstring hostname = hostnameAddress.substr(0, delimiterOffset);
    wstring port = hostnameAddress.substr(delimiterOffset + 1);

    if (!TryParsePortString(port, portResult))
    {
        WriteError(
            Constants::TcpTrace,
            "TryParseHostNameAddress: cannot convert '{0}' in address '{1}' to tcp port",
            port, hostnameAddress);

        return false;
    }

    hostnameResult = std::move(hostname);
    return true;
}

ErrorCode TcpTransportUtility::TryResolveHostNameAddress(
    wstring const & hostnameAddress,
    ResolveOptions::Enum addressType,
    std::vector<Endpoint> & endpoints)
{
    wstring hostname;
    std::uint16_t portValue;

    if (!TryParseHostNameAddress(hostnameAddress, hostname, portValue))
    {
        return ErrorCodeValue::InvalidAddress;
    }

    auto error = TcpTransportUtility::ResolveToAddresses(hostname, addressType, endpoints);
    if (!error.IsSuccess())
    {
        return error;
    }

    for (auto iter = endpoints.begin(); iter != endpoints.end(); ++ iter)
    {
        iter->put_Port(static_cast<unsigned short>(portValue));
    }

    return ErrorCode();
}

bool TcpTransportUtility::IsLocalEndpoint(Common::Endpoint const & endpoint)
{
    if (endpoint.IsLoopback())
    {
        return true;
    }

    // Is it one of the local addresses?
    vector<Endpoint> localAddresses;
    auto error = TcpTransportUtility::GetLocalAddresses(localAddresses, static_cast<ResolveOptions::Enum>(endpoint.get_AddressFamily()));
    if (!error.IsSuccess())
    {
        return false;
    }

    for (auto const & localAddress : localAddresses)
    {
        if (localAddress.EqualAddress(endpoint))
        {
            return true;
        }
    }

    return false;
}

ErrorCode TcpTransportUtility::ResolveToAddresses(wstring const & hostName, ResolveOptions::Enum options, vector<Endpoint> & addresses)
{
    addresses.clear();

    AddressInfo addressInfoHints = {};
    addressInfoHints.ai_family = options;
    addressInfoHints.ai_socktype = SOCK_STREAM;
    addressInfoHints.ai_protocol = IPPROTO_TCP;

    AddressList addressInfoList;
    auto error = ResolveHost(hostName, addressInfoHints, addressInfoList);
    if (!error.IsSuccess()) return error;

    for (auto ptr = addressInfoList.get(); ptr; ptr = ptr->ai_next)
    {
        Common::Endpoint endpoint(*ptr);
        auto duplicate = std::find(addresses.cbegin(), addresses.cend(), endpoint);
        if (duplicate == addresses.cend())
        {
            addresses.push_back(endpoint);
        }
    }

    if (addresses.empty())
    {
        WriteError(
            Constants::TcpTrace,
            "ResolveToAddresses: GetAddrInfo returned success but no address was resolved from '{0}'",
            hostName);

        return ErrorCodeValue::OperationFailed;
    }

    return ErrorCode();
}

ErrorCode TcpTransportUtility::GetLocalAddresses(vector<Endpoint> & result, ResolveOptions::Enum options)
{
    WriteNoise(Constants::TcpTrace, "GetLocalAddresses({0})", options);
    result.clear();
    ErrorCode error;
    using Scope = decltype(std::declval<Endpoint>().IpScopeLevel());
    multimap<Scope, Endpoint, std::greater<>> addrMap; // sort addresses by visibility

#ifdef PLATFORM_UNIX
    struct ifaddrs* addrStruct = NULL;
    if (getifaddrs(&addrStruct) < 0)
    {
        error = ErrorCode::FromErrno();
        WriteError(
            Constants::TcpTrace,
            "GetLocalAddresses: getifaddrs failed: {0}",
            error);

        return error;
    }

    auto freeAddresses = Common::OnScopeExit([addrStruct] { freeifaddrs(addrStruct); });

    for(ifaddrs* iter = addrStruct; iter != NULL; iter = iter->ifa_next)
    {
        if (iter->ifa_addr == NULL) continue; 
        if ((iter->ifa_addr->sa_family != AF_INET) && (iter->ifa_addr->sa_family != AF_INET6)) continue;

        Endpoint ep(*(iter->ifa_addr));
        if (ep.IsIPv4() && (options != ResolveOptions::IPv6))
        {
            addrMap.emplace(make_pair(ep.IpScopeLevel(), ep));
            continue;
        }

        if (ep.IsIPv6() && (options != ResolveOptions::IPv4))
        {
            addrMap.emplace(make_pair(ep.IpScopeLevel(), ep));
            continue;
        }
    }
#else
    PMIB_UNICASTIPADDRESS_TABLE addressTable;
    NETIO_STATUS retval = GetUnicastIpAddressTable((ADDRESS_FAMILY)options, &addressTable);
    if (retval != NO_ERROR)
    {
        error = ErrorCode::FromWin32Error(retval);
        WriteError(
            Constants::TcpTrace,
            "GetLocalAddresses: GetUnicastIpAddressTable failed: {0}",
            error);

        return ErrorCode::FromWin32Error(retval);
    }

    KFinally([=] { FreeMibTable(addressTable); });

    for (ULONG i = 0; i < addressTable->NumEntries; ++i)
    {
        switch (options)
        {
        case ResolveOptions::Unspecified:
            if (addressTable->Table[i].Address.si_family == AF_INET)
            {
                Endpoint ep((sockaddr const &)addressTable->Table[i].Address.Ipv4);
                addrMap.emplace(make_pair(ep.IpScopeLevel(), ep));
            }
            else
            {
                KInvariant(addressTable->Table[i].Address.si_family == AF_INET6);
                Endpoint ep((sockaddr const &)addressTable->Table[i].Address.Ipv6);
                addrMap.emplace(make_pair(ep.IpScopeLevel(), ep));
            }
            break;

        case ResolveOptions::IPv4:
            if (addressTable->Table[i].Address.si_family == AF_INET)
            {
                Endpoint ep((sockaddr const &)addressTable->Table[i].Address.Ipv4);
                addrMap.emplace(make_pair(ep.IpScopeLevel(), ep));
            }
            break;

        case ResolveOptions::IPv6:
            if (addressTable->Table[i].Address.si_family == AF_INET6)
            {
                Endpoint ep((sockaddr const &)addressTable->Table[i].Address.Ipv6);
                addrMap.emplace(make_pair(ep.IpScopeLevel(), ep));
            }
            break;

        default:
            return ErrorCodeValue::InvalidArgument;
        }
    }
#endif

    // Addresses is sorted in the following order:
    // global -> site local -> link local -> loopback
    for (auto & addrEntry : addrMap)
    {
        WriteNoise(Constants::TcpTrace, "GetLocalAddresses: {0}, scopeLevel={1}", addrEntry.second, (unsigned int)addrEntry.first);
        result.emplace_back(move(addrEntry.second));
    }

    return error;
}

ErrorCode TcpTransportUtility::GetFirstLocalAddress(Endpoint & localAddress, ResolveOptions::Enum options)
{
    vector<Endpoint> localAddresses;
    auto error = GetLocalAddresses(localAddresses, options);
    if (!error.IsSuccess()) { return error; }

    if (localAddresses.empty())
    {
        WriteWarning(Constants::TcpTrace, "No local addresses found");

        return ErrorCodeValue::InvalidAddress;
    }

    for (auto const & endpoint : localAddresses)
    {
        if (!endpoint.IsLoopback())
        {
            localAddress = endpoint;

            return ErrorCodeValue::Success;
        }
    }

    WriteWarning(Constants::TcpTrace, "No non-loopback addresses found");

    return ErrorCodeValue::InvalidAddress;
}

Endpoint TcpTransportUtility::ParseEndpointString(wstring const & address)
{
    Endpoint endpoint;

    if (TcpTransportUtility::TryParseEndpointString(address, endpoint).IsSuccess())
    {
        return endpoint;
    }

    Common::Assert::CodingError("Supplied ip address is invalid: {0}", address);
}

std::wstring TcpTransportUtility::ParseHostString(wstring const & address)
{
    wstring host;
    wstring port;
    if (TcpTransportUtility::TryParseHostPortString(address, host, port).IsSuccess())
    {
        return host;
    }

    Common::Assert::CodingError("Supplied ip address is invalid: {0}", address);
}

std::uint16_t TcpTransportUtility::ParsePortString(wstring const & address)
{
    wstring host;
    wstring port;
    if (TcpTransportUtility::TryParseHostPortString(address, host, port).IsSuccess())
    { 
        std::uint16_t clientConnectionPort = 0;
        if (TryParsePortString(port, clientConnectionPort))
        {
            return clientConnectionPort;
        }
    }

    Common::Assert::CodingError("Supplied ip address is invalid: {0}", address);
}

ErrorCode TcpTransportUtility::TryParseEndpointString(std::wstring const & address, Common::Endpoint & endpoint)
{
    wstring host;
    wstring port;

    ErrorCode error = TryParseHostPortString(address, host, port);
    if (!error.IsSuccess())
    {
        return error;
    }

    std::uint16_t portLong;
    if (!TryParsePortString(port, portLong))
    {
        WriteError(
            Constants::TcpTrace, "TryParseEndpointString: cannot convert '{0}' in address '{1}' to tcp port",
            port, address);

        return ErrorCodeValue::InvalidAddress;
    }

    error  = Endpoint::TryParse(host, endpoint);
    if (!error.IsSuccess())
    {
        return error;
    }

    endpoint.put_Port(static_cast<std::uint16_t>(portLong));
    return ErrorCodeValue::Success;;
}

ErrorCode TcpTransportUtility::TryParseHostPortString(std::wstring const & address, std::wstring & host, std::wstring & port)
{
    size_t startAddress = address.find(L"[");
    size_t endAddress;
    size_t portAddress;

    if (startAddress == wstring::npos) 
    {
        startAddress = 0;
        endAddress = address.find(L":");
        portAddress = endAddress + 1;
    }
    else
    {
        ++startAddress;
        endAddress = address.find(L"]:");
        portAddress = endAddress + 2;
    }

    if (endAddress == wstring::npos)
    {
        return ErrorCodeValue::InvalidAddress;
    }

    host = address.substr(startAddress, endAddress - startAddress);
    port = address.substr(portAddress);

    return ErrorCodeValue::Success;;
}

bool TcpTransportUtility::TryParsePortString(std::wstring const & portString, /* [out] */ std::uint16_t & port)
{
    // Replication addresses can carry a demux suffix after the port.
    return StringUtility::TryFromWString(IDatagramTransport::TargetAddressToTransportAddress(portString), port, 10);
}

bool TcpTransportUtility::IsValidEndpointString(std::wstring const & address)
{
    Endpoint endpoint;
    return TcpTransportUtility::TryParseEndpointString(address, endpoint).IsSuccess();
}

void TcpTransportUtility::EnableTcpFastLoopbackIfNeeded(
    Socket & socket,
    wstring const & traceId)
{
    if (!TransportConfig::GetConfig().TcpFastLoopbackEnabled)
    {
        WriteInfo(Constants::TcpTrace, traceId, "TCP fast loopback is disabled");
        return;
    }

    auto error = socket.EnableFastLoopback();
    WriteInfo(Constants::TcpTrace, traceId, "enable TCP fast loopback: {0}", error);
}

wstring TcpTransportUtility::ConstructAddressString(
    wstring const & ipAddressOrFQDN,
    unsigned int port)
{
    Endpoint endpoint;
    ErrorCode error = Endpoint::TryParse(ipAddressOrFQDN, endpoint);
    if (!error.IsSuccess())
    {
        // domain is hostname
        wstring result;
        StringWriter(result).Write("{0}:{1}", ipAddressOrFQDN, port);
        return result;
    }

    endpoint.put_Port(static_cast<unsigned short>(port));
    return endpoint.ToString();
}
