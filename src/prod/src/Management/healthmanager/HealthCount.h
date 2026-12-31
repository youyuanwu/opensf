// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Common/Win32Types.h"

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
            
            __declspec(property(get=get_TotalCount)) Common::Win32ULong TotalCount;
            Common::Win32ULong get_TotalCount() const { return static_cast<Common::Win32ULong>(totalCount_); }
            
            __declspec(property(get = get_ErrorCount)) Common::Win32ULong ErrorCount;
            Common::Win32ULong get_ErrorCount() const { return static_cast<Common::Win32ULong>(errorCount_); }

            __declspec(property(get = get_OkCount)) Common::Win32ULong OkCount;
            Common::Win32ULong get_OkCount() const { return static_cast<Common::Win32ULong>(okCount_); }

            __declspec(property(get = get_WarningCount)) Common::Win32ULong WarningCount;
            Common::Win32ULong get_WarningCount() const { return static_cast<Common::Win32ULong>(warningCount_); }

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
