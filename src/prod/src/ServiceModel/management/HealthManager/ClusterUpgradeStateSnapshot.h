// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Management
{
    namespace HealthManager
    {
        struct UnhealthyState
            : public Serialization::FabricSerializable
        {
        public:
            UnhealthyState();
            UnhealthyState(std::uint32_t errorCount, std::uint32_t totalCount);

            bool operator == (UnhealthyState const & other) const;
            bool operator != (UnhealthyState const & other) const;

            float GetUnhealthyPercent() const;
            static float GetUnhealthyPercent(std::uint32_t errorCount, std::uint32_t totalCount);

            FABRIC_FIELDS_02(ErrorCount, TotalCount)

            std::uint32_t ErrorCount;
            std::uint32_t TotalCount;
        };

        class ClusterUpgradeStateSnapshot
            : public Serialization::FabricSerializable
        {
            DENY_COPY(ClusterUpgradeStateSnapshot)

        public:
            // Type that defines health per upgrade domain.
            typedef std::pair<std::wstring, UnhealthyState> UpgradeDomainStatusPair;
            typedef std::map<std::wstring, UnhealthyState> UpgradeDomainStatusMap;

            ClusterUpgradeStateSnapshot();
            virtual ~ClusterUpgradeStateSnapshot();

            ClusterUpgradeStateSnapshot(ClusterUpgradeStateSnapshot && other);
            ClusterUpgradeStateSnapshot & operator = (ClusterUpgradeStateSnapshot && other);

            __declspec(property(get = get_GlobalUnhealthyState)) UnhealthyState const & GlobalUnhealthyState;
            UnhealthyState const & get_GlobalUnhealthyState() const { return globalUnhealthyState_; }
            
            __declspec(property(get = get_UpgradeDomainUnhealthyStates)) UpgradeDomainStatusMap const & UpgradeDomainUnhealthyStates;
            UpgradeDomainStatusMap const & get_UpgradeDomainUnhealthyStates() const { return upgradeDomainUnhealthyStates_; }

            bool IsValid() const;

            void SetGlobalState(std::uint32_t errorCount, std::uint32_t totalCount);

            void AddUpgradeDomainEntry(
                std::wstring const & upgradeDomainName,
                std::uint32_t errorCount,
                std::uint32_t totalCount);

            bool HasUpgradeDomainEntry(std::wstring const & upgradeDomainName) const;

            // Returns the percent associated with the upgrade domain name if an entry in the map exists
            // or error otherwise
            Common::ErrorCode TryGetUpgradeDomainEntry(
                std::wstring const & upgradeDomainName,
                /* [in][out] */ std::uint32_t & errorCount,
                /* [in][out] */ std::uint32_t & totalCount) const;

            bool IsGlobalDeltaRespected(
                std::uint32_t errorCount,
                std::uint32_t totalCount,
                unsigned char maxPercentDelta) const;
            
            void WriteTo(/* [in] */ Common::TextWriter & w, Common::FormatOptions const &) const;
                        
            FABRIC_FIELDS_02(globalUnhealthyState_, upgradeDomainUnhealthyStates_)

            static bool IsDeltaRespected(
                std::uint32_t baselineErrorCount,
                std::uint32_t baselineTotalCount,
                std::uint32_t errorCount,
                std::uint32_t totalCount,
                unsigned char maxPercentDelta);

        private:
            UnhealthyState globalUnhealthyState_;
            UpgradeDomainStatusMap upgradeDomainUnhealthyStates_;
        };
    }
}

DEFINE_USER_MAP_UTILITY(std::wstring, Management::HealthManager::UnhealthyState);
