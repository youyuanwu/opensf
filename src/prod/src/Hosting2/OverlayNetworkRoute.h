// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

namespace Hosting2
{
    class OverlayNetworkRoute : 
        public Common::IFabricJsonSerializable,
        private Common::TextTraceComponent<Common::TraceTaskCodes::Hosting>
    {
        using Common::TextTraceComponent<Common::TraceTaskCodes::Hosting>::WriteInfo;

    public:
        OverlayNetworkRoute();

        OverlayNetworkRoute(
            std::wstring ipAddress,
            std::wstring macAddress,
            std::wstring nodeIpAddress);

        ~OverlayNetworkRoute();

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(OverlayNetworkRoute::IPV4Address, ipAddress_, !ipAddress_.empty());
            fields.Field(OverlayNetworkRoute::MacAddress, macAddress_, !macAddress_.empty());
            fields.Field(OverlayNetworkRoute::NodeIpAddress, nodeIpAddress_, !nodeIpAddress_.empty());
        }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

    private:
        std::wstring ipAddress_;
        std::wstring macAddress_;
        std::wstring nodeIpAddress_;

        static Common::WStringLiteral const IPV4Address;
        static Common::WStringLiteral const MacAddress;
        static Common::WStringLiteral const NodeIpAddress;
    };
}
