// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "Transport/DatagramDeclarations.h"
#include "Transport/Constants.h"
#include "Transport/TransportConfig.h"

import std;
import opensf.asio;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.os.network;
import opensf.transport.endpoints;

using namespace Transport;
using namespace Common;

namespace Transport
{
    namespace ResolveOptions
    {
        bool TryParse(std::wstring const & input, Enum & result)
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
}

namespace
{
    using opensf::os::ip_family;

    std::optional<ip_family> AddressFamilyFilter(ResolveOptions::Enum options)
    {
        switch (options)
        {
        case ResolveOptions::Unspecified: return ip_family::any;
        case ResolveOptions::IPv4: return ip_family::ipv4;
        case ResolveOptions::IPv6: return ip_family::ipv6;
        default: return std::nullopt;
        }
    }

    Endpoint ToEndpoint(opensf::os::ip_address const & address)
    {
        if (address.family == ip_family::ipv4)
        {
            asio::ip::address_v4::bytes_type bytes;
            std::copy_n(address.bytes.begin(), bytes.size(), bytes.begin());
            return Endpoint(*asio::ip::tcp::endpoint(asio::ip::address_v4(bytes), 0).data());
        }
        auto ip = asio::ip::address_v6(address.bytes, address.scope_id);
        return Endpoint(*asio::ip::tcp::endpoint(ip, 0).data());
    }

    ErrorCode ToEndpoints(opensf::os::tcp_addresses const & resolved, std::uint16_t port,
        std::vector<Endpoint> & endpoints)
    {
        if (!resolved) return ErrorCode::FromWin32Error(resolved.error().value());
        if (resolved->empty()) return ErrorCodeValue::OperationFailed;

        endpoints.reserve(resolved->size());
        for (auto const & address : *resolved)
        {
            auto endpoint = ToEndpoint(address);
            endpoint.Port = port;
            if (std::find(endpoints.cbegin(), endpoints.cend(), endpoint) == endpoints.cend())
                endpoints.push_back(endpoint);
        }
        return ErrorCode::Success();
    }
}

bool TcpTransportUtility::IsLoopbackAddress(std::wstring const & address)
{
    Endpoint endpoint;
    if (TcpTransportUtility::TryParseEndpointString(address, endpoint).IsSuccess())
    {
        return endpoint.IsLoopback();
    }

    const std::wstring localhost = L"localhost:";
    return StringUtility::StartsWithCaseInsensitive(address, localhost);
}

ErrorCode TcpTransportUtility::GetLocalFqdn(std::wstring & hostname)
{
    auto name = opensf::os::canonical_hostname();
    if (!name)
    {
        WriteError(Constants::TcpTrace, "Canonical hostname lookup failed: {0}", name.error());
        return ErrorCode::FromWin32Error(name.error().value());
    }
    StringUtility::Utf8ToUtf16(*name, hostname);
    return hostname.empty() ? ErrorCodeValue::OperationFailed : ErrorCodeValue::Success;
}

bool TcpTransportUtility::TryParseHostNameAddress(
    std::wstring const & hostnameAddress,
    /* [out] */ std::wstring & hostnameResult,
    /* [out] */ std::uint16_t & portResult)
{
    std::size_t delimiterOffset = hostnameAddress.find(L":");
    if (delimiterOffset == std::wstring::npos)
    {
        WriteError(
            Constants::TcpTrace,
            "TryParseHostNameAddress: cannot find port in address string '{0}'",
            hostnameAddress);
        return false;
    }

    std::wstring hostname = hostnameAddress.substr(0, delimiterOffset);
    std::wstring port = hostnameAddress.substr(delimiterOffset + 1);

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
    std::wstring const & hostnameAddress,
    ResolveOptions::Enum addressType,
    std::vector<Endpoint> & endpoints)
{
    std::wstring hostname;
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
        iter->put_Port(portValue);
    }

    return ErrorCode();
}

ErrorCode TcpTransportUtility::AsyncResolveHostNameAddress(
    std::wstring const & hostnameAddress,
    ResolveOptions::Enum addressType,
    std::function<void(ErrorCode, std::vector<Endpoint>)> done,
    std::stop_token stop)
{
    std::wstring host;
    std::uint16_t port;
    if (!TryParseHostNameAddress(hostnameAddress, host, port)) return ErrorCodeValue::InvalidAddress;
    auto family = AddressFamilyFilter(addressType);
    if (!family || !done) return ErrorCodeValue::InvalidArgument;

    static auto resolver = make_global<opensf::os::tcp_resolver>();
    auto error = resolver->async_resolve(StringUtility::Utf16ToUtf8(host), *family,
        [port, done = std::move(done)](opensf::os::tcp_addresses resolved)
        {
            std::vector<Endpoint> endpoints;
            auto result = ToEndpoints(resolved, port, endpoints);
            done(result, std::move(endpoints));
        }, stop);
    return ErrorCode::FromWin32Error(error.value());
}

bool TcpTransportUtility::IsLocalEndpoint(Common::Endpoint const & endpoint)
{
    if (endpoint.IsLoopback())
    {
        return true;
    }

    // Is it one of the local addresses?
    std::vector<Endpoint> localAddresses;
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

ErrorCode TcpTransportUtility::ResolveToAddresses(std::wstring const & hostName, ResolveOptions::Enum options, std::vector<Endpoint> & addresses)
{
    addresses.clear();

    auto family = AddressFamilyFilter(options);
    if (!family) return ErrorCodeValue::InvalidArgument;
    auto resolved = opensf::os::resolve_tcp_addresses(StringUtility::Utf16ToUtf8(hostName), *family);
    if (!resolved)
    {
        WriteError(Constants::TcpTrace, "Address lookup for '{0}' failed: {1}", hostName, resolved.error());
        return ErrorCode::FromWin32Error(resolved.error().value());
    }

    return ToEndpoints(resolved, 0, addresses);
}

ErrorCode TcpTransportUtility::GetLocalAddresses(std::vector<Endpoint> & result, ResolveOptions::Enum options)
{
    WriteNoise(Constants::TcpTrace, "GetLocalAddresses({0})", options);
    result.clear();
    auto family = AddressFamilyFilter(options);
    if (!family) return ErrorCodeValue::InvalidArgument;
    auto addresses = opensf::os::local_addresses(*family);
    if (!addresses)
    {
        WriteError(Constants::TcpTrace, "GetLocalAddresses failed: {0}", addresses.error());
        return ErrorCode::FromWin32Error(addresses.error().value());
    }

    // Global, site, link, then loopback. Preserve interface order within each scope.
    std::multimap<Endpoint::ScopeLevel, Endpoint, std::greater<>> addrMap;
    for (auto const & address : *addresses)
    {
        auto endpoint = ToEndpoint(address);
        addrMap.emplace(endpoint.IpScopeLevel(), endpoint);
    }

    result.reserve(addrMap.size());
    for (auto & addrEntry : addrMap)
    {
        WriteNoise(Constants::TcpTrace, "GetLocalAddresses: {0}, scopeLevel={1}", addrEntry.second, (unsigned int)addrEntry.first);
        result.emplace_back(std::move(addrEntry.second));
    }

    return ErrorCode::Success();
}

ErrorCode TcpTransportUtility::GetFirstLocalAddress(Endpoint & localAddress, ResolveOptions::Enum options)
{
    std::vector<Endpoint> localAddresses;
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

Endpoint TcpTransportUtility::ParseEndpointString(std::wstring const & address)
{
    Endpoint endpoint;

    if (TcpTransportUtility::TryParseEndpointString(address, endpoint).IsSuccess())
    {
        return endpoint;
    }

    Common::Assert::CodingError("Supplied ip address is invalid: {0}", address);
}

std::wstring TcpTransportUtility::ParseHostString(std::wstring const & address)
{
    std::wstring host;
    std::wstring port;
    if (TcpTransportUtility::TryParseHostPortString(address, host, port).IsSuccess())
    {
        return host;
    }

    Common::Assert::CodingError("Supplied ip address is invalid: {0}", address);
}

std::uint16_t TcpTransportUtility::ParsePortString(std::wstring const & address)
{
    std::wstring host;
    std::wstring port;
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
    std::wstring host;
    std::wstring port;

    ErrorCode error = TryParseHostPortString(address, host, port);
    if (!error.IsSuccess())
    {
        return error;
    }

    std::uint16_t portValue;
    if (!TryParsePortString(port, portValue))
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

    endpoint.put_Port(portValue);
    return ErrorCodeValue::Success;;
}

ErrorCode TcpTransportUtility::TryParseHostPortString(std::wstring const & address, std::wstring & host, std::wstring & port)
{
    std::size_t startAddress = address.find(L"[");
    std::size_t endAddress;
    std::size_t portAddress;

    if (startAddress == std::wstring::npos)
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

    if (endAddress == std::wstring::npos)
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
    std::wstring const & traceId)
{
    if (!TransportConfig::GetConfig().TcpFastLoopbackEnabled)
    {
        WriteInfo(Constants::TcpTrace, traceId, "TCP fast loopback is disabled");
        return;
    }

    auto error = socket.EnableFastLoopback();
    if (error.IsError(ErrorCodeValue::NotImplemented)) return;
    WriteInfo(Constants::TcpTrace, traceId, "enable TCP fast loopback: {0}", error);
}

std::wstring TcpTransportUtility::ConstructAddressString(
    std::wstring const & ipAddressOrFQDN,
    unsigned int port)
{
    Endpoint endpoint;
    ErrorCode error = Endpoint::TryParse(ipAddressOrFQDN, endpoint);
    if (!error.IsSuccess())
    {
        // domain is hostname
        std::wstring result;
        StringWriter(result).Write("{0}:{1}", ipAddressOrFQDN, port);
        return result;
    }

    endpoint.put_Port(static_cast<std::uint16_t>(port));
    return endpoint.ToString();
}
