// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Transport
{
    // todo, leikong, remove ResolveOptions as it is a duplicate of Common::AddressFamily, need to move TryParse and WriteTo over
    namespace ResolveOptions
    {
        enum Enum
        {
            Invalid = -1,
            Unspecified = AF_UNSPEC,
            IPv4 = AF_INET,
            IPv6 = AF_INET6
        };

        bool TryParse(std::wstring const & input, Enum & output);
        void WriteToTextWriter(Common::TextWriter & w, Enum const & e);
    }

    class TcpTransportUtility : public Common::TextTraceComponent<Common::TraceTaskCodes::Transport>
    {
    public:
        static Common::ErrorCode GetLocalFqdn(std::wstring & hostname);

        static Common::ErrorCode ResolveToAddresses(
            std::wstring const & hostName,
            ResolveOptions::Enum options,
            std::vector<Common::Endpoint> & resolved);

        static Common::ErrorCode GetLocalAddresses(
            std::vector<Common::Endpoint> & localAddresses,
            ResolveOptions::Enum options = ResolveOptions::Unspecified);

        static Common::ErrorCode GetFirstLocalAddress(
            Common::Endpoint & localAddress,
            ResolveOptions::Enum options = ResolveOptions::Unspecified);

        static bool IsValidEndpointString(std::wstring const & address);

        static Common::Endpoint ParseEndpointString(std::wstring const & address);

        static std::wstring ParseHostString(std::wstring const & address);

        static uint16 ParsePortString(std::wstring const & address);

        static Common::ErrorCode TryParseEndpointString(std::wstring const & address, Common::Endpoint & endpoint);

        static Common::ErrorCode TryParseHostPortString(std::wstring const & address, std::wstring & host, std::wstring & port);

        static bool TryParsePortString(std::wstring const & portString, uint16 & port);

        static bool IsLoopbackAddress(std::wstring const & address);

        // Note: local != loopback
        static bool IsLocalEndpoint(Common::Endpoint const & endpoint);

        static bool TryParseHostNameAddress(
            std::wstring const & hostnameAddress,
            std::wstring & hostnameResult,
            uint16 & portResult);

        static Common::ErrorCode TryResolveHostNameAddress(
            std::wstring const & hostnameAddress,
            ResolveOptions::Enum addressType,
            std::vector<Common::Endpoint> & endpoints);

        static void EnableTcpFastLoopbackIfNeeded(
            Common::Socket & socket,
            std::wstring const & traceId);

        static std::wstring TcpTransportUtility::ConstructAddressString(
            std::wstring const & ipAddressOrFQDN,
            uint port);
   };
}
