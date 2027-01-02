// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    struct DigestedServiceTypesDescription;
    struct ServiceManifestDescription;
    struct ServiceTypeDescription 
        : public Serialization::FabricSerializable
    {
    public:
        ServiceTypeDescription();
        ServiceTypeDescription(ServiceTypeDescription const & other);
        ServiceTypeDescription(ServiceTypeDescription && other);

        ServiceTypeDescription const & operator = (ServiceTypeDescription const & other);
        ServiceTypeDescription const & operator = (ServiceTypeDescription && other);

        bool operator == (ServiceTypeDescription const & other) const;
        bool operator != (ServiceTypeDescription const & other) const;

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        static void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [in] */ std::vector<ServiceTypeDescription> const & serviceTypes,
            /* [out] */ FABRIC_SERVICE_TYPE_DESCRIPTION_LIST & publicServiceTypes);

        void ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_SERVICE_TYPE_DESCRIPTION & publicDescription) const;
        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_SERVICE_TYPE_DESCRIPTION const & publicDescription);
        void clear();

        std::wstring ToString() const;

        FABRIC_FIELDS_08(IsStateful, ServiceTypeName, PlacementConstraints, HasPersistedState, UseImplicitHost, Extensions, LoadMetrics, ServicePlacementPolicies);

    public:
        bool IsStateful;
        std::wstring ServiceTypeName;
        std::wstring PlacementConstraints;
        bool HasPersistedState;
        bool UseImplicitHost;
        std::vector<DescriptionExtension> Extensions;
        std::vector<ServiceLoadMetricDescription> LoadMetrics;
        std::vector<ServicePlacementPolicyDescription> ServicePlacementPolicies;

        static constexpr auto json_fields = std::tuple{
            "Kind", Common::JsonOutputMember<[](auto const & model) {
                return std::wstring(model.IsStateful ? L"Stateful" : L"Stateless");
            }>{},
            "IsStateful", &ServiceTypeDescription::IsStateful,
            "ServiceTypeName", &ServiceTypeDescription::ServiceTypeName,
            "PlacementConstraints", &ServiceTypeDescription::PlacementConstraints,
            "HasPersistedState", Common::JsonConditionalMember<&ServiceTypeDescription::HasPersistedState,
                [](auto const & model) { return model.IsStateful; }>{},
            "UseImplicitHost", Common::JsonConditionalMember<&ServiceTypeDescription::UseImplicitHost,
                [](auto const & model) { return !model.IsStateful; }>{},
            "Extensions", &ServiceTypeDescription::Extensions,
            "LoadMetrics", &ServiceTypeDescription::LoadMetrics,
            "ServicePlacementPolicies", &ServiceTypeDescription::ServicePlacementPolicies};

    private:
        friend struct DigestedServiceTypesDescription;
        friend struct ServiceManifestDescription;

		void ReadFromXml(Common::XmlReaderUPtr const &, bool isStateful);
        void ParsePlacementConstraints(Common::XmlReaderUPtr const & xmlReader);
        void ParseLoadBalancingMetics(Common::XmlReaderUPtr const & xmlReader);
        void ParseExtensions(Common::XmlReaderUPtr const & xmlReader);
        void ParseServicePlacementPolicies(Common::XmlReaderUPtr const & xmlReader);
		
		Common::ErrorCode WriteToXml(Common::XmlWriterUPtr const &);
		Common::ErrorCode WritePlacementConstraints(Common::XmlWriterUPtr const & xmlWriter);
		Common::ErrorCode WriteLoadBalancingMetics(Common::XmlWriterUPtr const & xmlWriter);
		Common::ErrorCode WriteExtensions(Common::XmlWriterUPtr const & xmlWriter);
		Common::ErrorCode WriteServicePlacementPolicies(Common::XmlWriterUPtr const & xmlWriter);

    };
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::ServiceTypeDescription);
