// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace ServiceModel
{
    // Base class for all health statistics filters
    class HealthStatisticsFilter
    {
        DENY_COPY(HealthStatisticsFilter)

    public:
        HealthStatisticsFilter();
        explicit HealthStatisticsFilter(bool excludeHealthStatistics);

        HealthStatisticsFilter(HealthStatisticsFilter && other) = default;
        HealthStatisticsFilter & operator = (HealthStatisticsFilter && other) = default;

        virtual ~HealthStatisticsFilter();

        __declspec(property(get=get_ExcludeHealthStatistics)) bool ExcludeHealthStatistics;
        bool get_ExcludeHealthStatistics() const { return excludeHealthStatistics_; }

        virtual std::wstring ToString() const = 0;

    protected:
        std::wstring ToJsonString() const;
        Common::ErrorCode FromJsonString(std::wstring const & str);
        void SetExcludeHealthStatistics(bool value) { excludeHealthStatistics_ = value; }

    private:
        bool excludeHealthStatistics_;
    };
}

