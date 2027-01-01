// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <functional>
#include <stop_token>
#include <vector>

namespace Transport
{
    // todo, leikong, remove ResolveOptions as it is a duplicate of Common::AddressFamily, need to move TryParse and WriteTo over
    namespace ResolveOptions
    {
        enum Enum
        {
            Invalid = -1,
            Unspecified = Common::AddressFamily::Unspecified,
            IPv4 = Common::AddressFamily::InterNetwork,
            IPv6 = Common::AddressFamily::InterNetworkV6
        };

        /* [success(return)] */ bool TryParse(std::wstring const & input, /* [out] */ Enum & output);
        void WriteToTextWriter(Common::TextWriter & w, Enum const & e);
    }

    class TcpTransportUtility : public Common::TextTraceComponent<Common::TraceTaskCodes::Transport>
    {
    public:
        static Common::ErrorCode GetLocalFqdn(std::wstring & hostname);

        static Common::ErrorCode ResolveToAddresses(
            std::wstring const & hostName,
            ResolveOptions::Enum options,
            /* [out] */ std::vector<Common::Endpoint> & resolved);

        static Common::ErrorCode GetLocalAddresses(
            /* [out] */ std::vector<Common::Endpoint> & localAddresses,
            ResolveOptions::Enum options = ResolveOptions::Unspecified);

        static Common::ErrorCode GetFirstLocalAddress(
            /* [out] */ Common::Endpoint & localAddress,
            ResolveOptions::Enum options = ResolveOptions::Unspecified);

        static bool IsValidEndpointString(std::wstring const & address);

        static Common::Endpoint ParseEndpointString(std::wstring const & address);

        static std::wstring ParseHostString(std::wstring const & address);

        static std::uint16_t ParsePortString(std::wstring const & address);

        static Common::ErrorCode TryParseEndpointString(std::wstring const & address, Common::Endpoint & endpoint);

        static Common::ErrorCode TryParseHostPortString(std::wstring const & address, std::wstring & host, std::wstring & port);

        /* [success(return)] */ static bool TryParsePortString(std::wstring const & portString, /* [out] */ std::uint16_t & port);

        static bool IsLoopbackAddress(std::wstring const & address);

        // Note: local != loopback
        static bool IsLocalEndpoint(Common::Endpoint const & endpoint);

        /* [success(return)] */ static bool TryParseHostNameAddress(
            std::wstring const & hostnameAddress,
            /* [out] */ std::wstring & hostnameResult,
            /* [out] */ std::uint16_t & portResult);

        static Common::ErrorCode TryResolveHostNameAddress(
            std::wstring const & hostnameAddress,
            ResolveOptions::Enum addressType,
            /* [out] */ std::vector<Common::Endpoint> & endpoints);

        static Common::ErrorCode AsyncResolveHostNameAddress(
            std::wstring const & hostnameAddress,
            ResolveOptions::Enum addressType,
            std::function<void(Common::ErrorCode, std::vector<Common::Endpoint>)> done,
            std::stop_token stop);

        static void EnableTcpFastLoopbackIfNeeded(
            Common::Socket & socket,
            std::wstring const & traceId);

        static std::wstring TcpTransportUtility::ConstructAddressString(
            std::wstring const & ipAddressOrFQDN,
            unsigned int port);
   };
}
