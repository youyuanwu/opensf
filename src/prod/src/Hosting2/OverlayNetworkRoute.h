// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <tuple>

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
            fields.Reflect(*this, json_fields);
        }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

    private:
        std::wstring ipAddress_;
        std::wstring macAddress_;
        std::wstring nodeIpAddress_;

    public:
        static constexpr auto json_fields = std::tuple{
            "IPV4Address", Common::JsonConditionalMember<&OverlayNetworkRoute::ipAddress_,
                [](auto const & model) { return !model.ipAddress_.empty(); }>{},
            "MacAddress", Common::JsonConditionalMember<&OverlayNetworkRoute::macAddress_,
                [](auto const & model) { return !model.macAddress_.empty(); }>{},
            "NodeIpAddress", Common::JsonConditionalMember<&OverlayNetworkRoute::nodeIpAddress_,
                [](auto const & model) { return !model.nodeIpAddress_.empty(); }>{}};
    };
}
