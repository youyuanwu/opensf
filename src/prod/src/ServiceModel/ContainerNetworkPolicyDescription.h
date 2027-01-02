// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    /* <ContainerNetworkPolicy> element
       Example:
       <ContainerNetworkPolicy NetworkRef="Network1">
          <EndpointBinding EndpointRef="Endpoint1" />
       </ContainerNetworkPolicy>
    */
    struct NetworkPoliciesDescription;
    struct ContainerNetworkPolicyDescription
        : public Serialization::FabricSerializable
    {
    public:
        ContainerNetworkPolicyDescription();
        ContainerNetworkPolicyDescription(ContainerNetworkPolicyDescription const & other);
        ContainerNetworkPolicyDescription(ContainerNetworkPolicyDescription && other);

        ContainerNetworkPolicyDescription const & operator = (ContainerNetworkPolicyDescription const & other);
        ContainerNetworkPolicyDescription const & operator = (ContainerNetworkPolicyDescription && other);

        bool operator == (ContainerNetworkPolicyDescription const & other) const;
        bool operator != (ContainerNetworkPolicyDescription const & other) const;

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        static Common::ErrorCode FromString(std::wstring const & containerNetworkPolicyDescriptionStr, /* [out] */ ContainerNetworkPolicyDescription & containerNetworkPolicyDescription);

        FABRIC_FIELDS_02(NetworkRef, EndpointBindings);

    public:
        std::wstring NetworkRef;
        std::vector<ServiceModel::ContainerNetworkPolicyEndpointBindingDescription> EndpointBindings;
        static constexpr auto json_fields = std::tuple{
            "NetworkRef", &ContainerNetworkPolicyDescription::NetworkRef,
            "EndpointBindings", &ContainerNetworkPolicyDescription::EndpointBindings};

    private:
        friend struct NetworkPoliciesDescription;
        void ReadFromXml(Common::XmlReaderUPtr const &);
        Common::ErrorCode WriteToXml(Common::XmlWriterUPtr const &);
        void clear();
    };
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::ContainerNetworkPolicyDescription)