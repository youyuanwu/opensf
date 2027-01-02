// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace Management
{
    namespace FaultAnalysisService
    {
        class ChaosParameters
            : public Serialization::FabricSerializable
            , public Common::IFabricJsonSerializable
        {
        public:

            ChaosParameters();

            // The copy constructor here is required for
            // JSON serialization of a map that has
            // ChaosParameters as a value of a map entry
            // Such a map exists in ChaosSchedule
            ChaosParameters(ChaosParameters const &) = default;
            ChaosParameters(ChaosParameters &&) = default;
            ChaosParameters & operator = (ChaosParameters const & other) = default;
            ChaosParameters & operator = (ChaosParameters && other) = default;

            __declspec(property(get = get_MaxClusterStabilizationTimeoutInSeconds)) std::uint32_t const & MaxClusterStabilizationTimeoutInSeconds;
            __declspec(property(get = get_MaxConcurrentFaults)) std::uint32_t const & MaxConcurrentFaults;
            __declspec(property(get = get_WaitTimeBetweenIterationsInSeconds)) std::uint32_t const & WaitTimeBetweenIterationsInSeconds;
            __declspec(property(get = get_WaitTimeBetweenFaultsInSeconds)) std::uint32_t const & WaitTimeBetweenFaultsInSeconds;
            __declspec(property(get = get_TimeToRunInSeconds)) std::uint64_t const & TimeToRunInSeconds;
            __declspec(property(get = get_EnableMoveReplicaFaults)) bool const & EnableMoveReplicaFaults;
            __declspec(property(get = get_HealthPolicy)) std::shared_ptr<ServiceModel::ClusterHealthPolicy> const & HealthPolicy;
            __declspec(property(get = get_EventContextMap)) EventContextMap const & Context;
            __declspec(property(get = get_ChaosTargetFilter)) std::shared_ptr<ChaosTargetFilter> const & TargetFilter;

            std::uint32_t const & get_MaxClusterStabilizationTimeoutInSeconds() const { return maxClusterStabilizationTimeoutInSeconds_; }
            std::uint32_t const & get_MaxConcurrentFaults() const { return maxConcurrentFaults_; }
            std::uint32_t const & get_WaitTimeBetweenIterationsInSeconds() const { return waitTimeBetweenIterationsInSeconds_; }
            std::uint32_t const & get_WaitTimeBetweenFaultsInSeconds() const { return waitTimeBetweenFaultsInSeconds_; }
            std::uint64_t const & get_TimeToRunInSeconds() const { return timeToRunInSeconds_; }
            bool const & get_EnableMoveReplicaFaults() const { return enableMoveReplicaFaults_; }
            std::shared_ptr<ServiceModel::ClusterHealthPolicy> const & get_HealthPolicy() const { return healthPolicy_; }
            EventContextMap const & get_EventContextMap() const { return eventContextMap_; }
            std::shared_ptr<ChaosTargetFilter> const & get_ChaosTargetFilter() const { return chaosTargetFilter_; }

            Common::ErrorCode FromPublicApi(FABRIC_CHAOS_PARAMETERS const &);
            void ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_CHAOS_PARAMETERS &) const;

            Common::ErrorCode Validate() const;

            FABRIC_FIELDS_09(
              maxClusterStabilizationTimeoutInSeconds_,
              maxConcurrentFaults_,
              waitTimeBetweenIterationsInSeconds_,
              waitTimeBetweenFaultsInSeconds_,
              timeToRunInSeconds_,
              enableMoveReplicaFaults_,
              eventContextMap_,
              healthPolicy_,
              chaosTargetFilter_);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

        private:

            std::uint32_t maxClusterStabilizationTimeoutInSeconds_;
            std::uint32_t maxConcurrentFaults_;
            std::uint32_t waitTimeBetweenIterationsInSeconds_;
            std::uint32_t waitTimeBetweenFaultsInSeconds_;
            std::uint64_t timeToRunInSeconds_;
            bool enableMoveReplicaFaults_;
            std::shared_ptr<ServiceModel::ClusterHealthPolicy> healthPolicy_;
            EventContextMap eventContextMap_;
            std::shared_ptr<ChaosTargetFilter> chaosTargetFilter_;

        public:
            static constexpr auto json_fields = std::tuple{
                "MaxClusterStabilizationTimeoutInSeconds", Common::JsonWireMember<&ChaosParameters::maxClusterStabilizationTimeoutInSeconds_>{},
                "MaxConcurrentFaults", Common::JsonWireMember<&ChaosParameters::maxConcurrentFaults_>{},
                "WaitTimeBetweenIterationsInSeconds", Common::JsonWireMember<&ChaosParameters::waitTimeBetweenIterationsInSeconds_>{},
                "WaitTimeBetweenFaultsInSeconds", Common::JsonWireMember<&ChaosParameters::waitTimeBetweenFaultsInSeconds_>{},
                "TimeToRunInSeconds", Common::JsonWireMember<&ChaosParameters::timeToRunInSeconds_>{},
                "EnableMoveReplicaFaults", &ChaosParameters::enableMoveReplicaFaults_,
                "ClusterHealthPolicy", Common::JsonConditionalMember<&ChaosParameters::healthPolicy_,
                    [](auto const & model) { return model.healthPolicy_ != nullptr; }>{},
                "Context", &ChaosParameters::eventContextMap_,
                "ChaosTargetFilter", Common::JsonConditionalMember<&ChaosParameters::chaosTargetFilter_,
                    [](auto const & model) { return model.chaosTargetFilter_ != nullptr; }>{}};
        };
    }
}

DEFINE_USER_ARRAY_UTILITY(Management::FaultAnalysisService::ChaosParameters);
DEFINE_USER_MAP_UTILITY(std::wstring, Management::FaultAnalysisService::ChaosParameters);
