// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstdint>
#include <tuple>

namespace Hosting2
{
    class OverlayNetworkRoutingInformation : 
        public Common::IFabricJsonSerializable,
        private Common::TextTraceComponent<Common::TraceTaskCodes::Hosting>
    {
        using Common::TextTraceComponent<Common::TraceTaskCodes::Hosting>::WriteInfo;

    public:
        OverlayNetworkRoutingInformation(
            std::wstring networkName,
            std::wstring nodeIpAddress,
            std::wstring instanceID,
            std::int64_t sequenceNumber,
            bool isDelta,
            std::vector<OverlayNetworkRouteSPtr> overlayNetworkRoutes);

        ~OverlayNetworkRoutingInformation();

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

        void OverlayNetworkRoutingInformation::WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        __declspec(property(get = get_NetworkName)) std::wstring const & NetworkName;
        std::wstring const & get_NetworkName() const { return networkName_; }

        __declspec(property(get = get_NodeIpAddress)) std::wstring const & NodeIpAddress;
        std::wstring const & get_NodeIpAddress() const { return nodeIpAddress_; }

        __declspec(property(get = get_SequenceNumber)) std::int64_t SequenceNumber;
        std::int64_t get_SequenceNumber() const { return sequenceNumber_; }

        __declspec(property(get = get_IsDelta)) bool IsDelta;
        bool get_IsDelta() const { return isDelta_; }

        __declspec(property(get = get_OverlayNetworkDefinition, put = set_OverlayNetworkDefinition)) OverlayNetworkDefinitionSPtr const & OverlayNetworkDefinition;
        OverlayNetworkDefinitionSPtr const & get_OverlayNetworkDefinition() const { return overlayNetworkDefinition_; }
        inline void set_OverlayNetworkDefinition(OverlayNetworkDefinitionSPtr value) { overlayNetworkDefinition_ = value; }

        __declspec(property(get = get_OverlayNetworkRoutes)) std::vector<OverlayNetworkRouteSPtr> const & OverlayNetworkRoutes;
        std::vector<OverlayNetworkRouteSPtr> const & get_OverlayNetworkRoutes() const { return overlayNetworkRoutes_; }

    private:
        std::wstring networkName_;
        std::wstring nodeIpAddress_;
        std::wstring instanceID_;
        std::int64_t sequenceNumber_;
        bool isDelta_;
        OverlayNetworkDefinitionSPtr overlayNetworkDefinition_;
        std::vector<OverlayNetworkRouteSPtr> overlayNetworkRoutes_;

    public:
        static constexpr auto json_fields = std::tuple{
            "NetworkName", Common::JsonConditionalMember<&OverlayNetworkRoutingInformation::networkName_,
                [](auto const & model) { return !model.networkName_.empty(); }>{},
            "InfraIPAddress", Common::JsonConditionalMember<&OverlayNetworkRoutingInformation::nodeIpAddress_,
                [](auto const & model) { return !model.nodeIpAddress_.empty(); }>{},
            "InstanceID", Common::JsonConditionalMember<&OverlayNetworkRoutingInformation::instanceID_,
                [](auto const & model) { return !model.instanceID_.empty(); }>{},
            "SequenceNumber", Common::JsonNumberMember<&OverlayNetworkRoutingInformation::sequenceNumber_>{},
            "IsDelta", &OverlayNetworkRoutingInformation::isDelta_,
            "NetworkDefinition", Common::JsonConditionalMember<&OverlayNetworkRoutingInformation::overlayNetworkDefinition_,
                [](auto const & model) { return model.overlayNetworkDefinition_ != nullptr; }>{},
            "Endpoints", Common::JsonConditionalMember<&OverlayNetworkRoutingInformation::overlayNetworkRoutes_,
                [](auto const & model) { return !model.overlayNetworkRoutes_.empty(); }>{}};
    };
}
