// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

#include <cstdint>

namespace ServiceModel
{
    struct ApplicationHealthPolicy;
    struct ServiceTypeHealthPolicy 
        : public Serialization::FabricSerializable
    {
    public:
        ServiceTypeHealthPolicy();
        ServiceTypeHealthPolicy(
            std::uint8_t maxPercentUnhealthyServices,
            std::uint8_t maxPercentUnhealthyPartitionsPerService,
            std::uint8_t maxPercentUnhealthyReplicasPerPartition);
        ServiceTypeHealthPolicy(ServiceTypeHealthPolicy const & other) = default;
        ServiceTypeHealthPolicy & operator = (ServiceTypeHealthPolicy const & other) = default;
        
        ServiceTypeHealthPolicy(ServiceTypeHealthPolicy && other) = default;
        ServiceTypeHealthPolicy & operator = (ServiceTypeHealthPolicy && other) = default;

        bool operator == (ServiceTypeHealthPolicy const & other) const;
        bool operator != (ServiceTypeHealthPolicy const & other) const;

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        std::wstring ToString() const;
        static Common::ErrorCode FromString(std::wstring const & serviceTypeHealthPolicyStr, /* [out] */ ServiceTypeHealthPolicy & serviceTypeHealthPolicy);

        Common::ErrorCode FromPublicApi(FABRIC_SERVICE_TYPE_HEALTH_POLICY const & publicServiceTypeHealthPolicy);
        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_SERVICE_TYPE_HEALTH_POLICY & publicServiceTypeHealthPolicy) const;

        Common::ErrorCode FromPublicApi(
            FABRIC_SERVICE_TYPE_HEALTH_POLICY_MAP_ITEM const & publicServiceTypeHealthPolicyItem,
            /* [out] */ std::wstring & serviceTypeName);
        void ToPublicApiMapItem(
            /* [in] */ Common::ScopedHeap & heap,
            std::wstring const & serviceTypeName,
            /* [out] */ FABRIC_SERVICE_TYPE_HEALTH_POLICY_MAP_ITEM & publicServiceTypeHealthPolicyItem) const;

        bool TryValidate(/* [out] */ std::wstring & validationErrorMessage) const;

        void clear();

        FABRIC_FIELDS_03(MaxPercentUnhealthyServices, MaxPercentUnhealthyPartitionsPerService, MaxPercentUnhealthyReplicasPerPartition);

    public:
        std::uint8_t MaxPercentUnhealthyServices;
        std::uint8_t MaxPercentUnhealthyPartitionsPerService;
        std::uint8_t MaxPercentUnhealthyReplicasPerPartition;

    private:
        friend struct ApplicationHealthPolicy;

        void ReadFromXml(Common::XmlReaderUPtr const &);
		Common::ErrorCode WriteToXml(Common::XmlWriterUPtr const &, bool isDefault, std::wstring const & name = L"");

    public:
        static constexpr auto json_fields = std::tuple{
            "MaxPercentUnhealthyServices", Common::JsonWireMember<&ServiceTypeHealthPolicy::MaxPercentUnhealthyServices>{},
            "MaxPercentUnhealthyPartitionsPerService", Common::JsonWireMember<&ServiceTypeHealthPolicy::MaxPercentUnhealthyPartitionsPerService>{},
            "MaxPercentUnhealthyReplicasPerPartition", Common::JsonWireMember<&ServiceTypeHealthPolicy::MaxPercentUnhealthyReplicasPerPartition>{}};
    };

    typedef std::map<std::wstring, ServiceTypeHealthPolicy> ServiceTypeHealthPolicyMap;
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::ServiceTypeHealthPolicy);
DEFINE_USER_MAP_UTILITY(std::wstring, ServiceModel::ServiceTypeHealthPolicy);
