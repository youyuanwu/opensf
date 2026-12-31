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
        class HealthCount
        {
            DENY_COPY(HealthCount);

        public:
            HealthCount();
            ~HealthCount();

            HealthCount(HealthCount && other);
            HealthCount & operator = (HealthCount && other);
            
            __declspec(property(get=get_TotalCount)) std::uint32_t TotalCount;
            std::uint32_t get_TotalCount() const { return static_cast<std::uint32_t>(totalCount_); }
            
            __declspec(property(get = get_ErrorCount)) std::uint32_t ErrorCount;
            std::uint32_t get_ErrorCount() const { return static_cast<std::uint32_t>(errorCount_); }

            __declspec(property(get = get_OkCount)) std::uint32_t OkCount;
            std::uint32_t get_OkCount() const { return static_cast<std::uint32_t>(okCount_); }

            __declspec(property(get = get_WarningCount)) std::uint32_t WarningCount;
            std::uint32_t get_WarningCount() const { return static_cast<std::uint32_t>(warningCount_); }

            void AddResult(FABRIC_HEALTH_STATE result);

            bool IsHealthy(unsigned char maxPercentUnhealthy) const;

            HealthStateCount GetHealthStateCount() const { return HealthStateCount(OkCount, WarningCount, ErrorCount); }

            FABRIC_HEALTH_STATE GetHealthState(unsigned char maxPercentUnhealthy) const;

            void WriteTo(/* [in] */ Common::TextWriter & w, Common::FormatOptions const &) const;
            static std::string AddField(Common::TraceEvent & traceEvent, std::string const & name);
            void FillEventData(Common::TraceEventContext & context) const;
            
            static bool IsRelevant(FABRIC_HEALTH_STATE aggregatedHealthState, FABRIC_HEALTH_STATE targetHealthState);

            static std::vector<ServiceModel::HealthEvaluation> FilterUnhealthy(
                std::vector<ServiceModel::HealthEvaluation> const & entries, 
                FABRIC_HEALTH_STATE aggregatedHealthState);

        protected:
            std::uint64_t okCount_;
            std::uint64_t warningCount_;
            std::uint64_t errorCount_;
            std::uint64_t totalCount_;
        };
    }
}
