// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    // <NetworkPolicies> element
    struct ServicePackageDescription;
    struct NetworkPoliciesDescription
        : public Serialization::FabricSerializable
    {
    public:
        NetworkPoliciesDescription();
        NetworkPoliciesDescription(NetworkPoliciesDescription const & other);
        NetworkPoliciesDescription(NetworkPoliciesDescription && other);

        NetworkPoliciesDescription const & operator = (NetworkPoliciesDescription const & other);
        NetworkPoliciesDescription const & operator = (NetworkPoliciesDescription && other);

        bool operator == (NetworkPoliciesDescription const & other) const;
        bool operator != (NetworkPoliciesDescription const & other) const;

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        static Common::ErrorCode FromString(std::wstring const & networkPoliciesDescriptionStr, /* [out] */ NetworkPoliciesDescription & networkPoliciesDescription);

        FABRIC_FIELDS_01(ContainerNetworkPolicies);

    public:        
        std::vector<ServiceModel::ContainerNetworkPolicyDescription> ContainerNetworkPolicies;
        static constexpr auto json_fields = std::tuple{"ContainerNetworkPolicies", &NetworkPoliciesDescription::ContainerNetworkPolicies};

    private:
        friend struct ServicePackageDescription;
        void ReadFromXml(Common::XmlReaderUPtr const &);
        Common::ErrorCode WriteToXml(Common::XmlWriterUPtr const &);
        void clear();
    };
}