// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Federation
{
    class GlobalTimeManager
    {
        DENY_COPY(GlobalTimeManager);

    public:
        GlobalTimeManager(SiteNode & site, Common::RwLock & lock);

        std::int64_t GetEpoch() const { return epoch_; }

        void Start();

        void BecomeLeader();

        void UpdateRange(GlobalTimeExchangeHeader const & header);

        std::int64_t GetInfo(std::int64_t & lowerLimit, std::int64_t & upperLimit, bool isAuthority);

        void AddGlobalTimeExchangeHeader(Transport::Message & message, PartnerNodeSPtr const & target);
        void UpdatePartnerNodeUpperLimit(GlobalTimeExchangeHeader const & header, PartnerNodeSPtr const & target) const;

        void CheckHealth();

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;

    private:
        class UpdateEpochAsyncOperation;

        void Refresh();

        bool IsLeader() const;
        std::int64_t GetUpperLimit(Common::StopwatchTime time);
        std::int64_t GetLowerLimit(Common::StopwatchTime time);

        std::int64_t GenerateEpoch(std::int64_t currentEpoch);
        Common::TimeSpan IncreaseEpoch(std::int64_t epoch);
        void OnUpdateCompleted(Common::AsyncOperationSPtr const & operation);

        SiteNode & site_;
        Common::RwLock & lock_;
        std::int64_t epoch_;
        Common::TimeSpan upperLimit_;
        Common::TimeSpan lowerLimit_;
        Common::StopwatchTime lastRefresh_;
        bool isAuthority_;
        bool isUpdatingEpoch_;
        Common::StopwatchTime leaderStartTime_;
        Common::StopwatchTime lastTraceTime_;
    };
}
