// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    namespace FailoverManagerComponent
    {
        class QueueCounts
        {
        public:
            QueueCounts(
                bool isFabricUpgrading,
                std::uint64_t commonQueueLength,
                std::uint64_t queryQueueLength,
                std::uint64_t failoverUnitQueueLength,
                std::uint64_t commitQueueLength,
                int commonQueueCompleted,
                int queryQueueCompleted,
                int failoverUnitQueueCompleted,
                int commitQueueCompleted);

            __declspec (property(get = get_CommonQueueLength, put = set_CommonQueueLength)) std::uint64_t CommonQueueLength;
            std::uint64_t get_CommonQueueLength() const { return commonQueueLength_; }
            void set_CommonQueueLength(std::uint64_t commonQueueLength) { commonQueueLength_ = commonQueueLength; }

            __declspec (property(get = get_QueryQueueLength, put = set_QueryQueueLength)) std::uint64_t QueryQueueLength;
            std::uint64_t get_QueryQueueLength() const { return queryQueueLength_; }
            void set_QueryQueueLength(std::uint64_t queryQueueLength) { queryQueueLength_ = queryQueueLength; }

            __declspec (property(get = get_FailoverUnitQueueLength, put = set_FailoverUnitQueueLength)) std::uint64_t FailoverUnitQueueLength;
            std::uint64_t get_FailoverUnitQueueLength() const { return failoverUnitQueueLength_; }
            void set_FailoverUnitQueueLength(std::uint64_t failoverUnitQueueLength) { failoverUnitQueueLength_ = failoverUnitQueueLength; }

            __declspec (property(get = get_CommitQueueLength, put = set_CommitQueueLength)) std::uint64_t CommitQueueLength;
            std::uint64_t get_CommitQueueLength() const { return commitQueueLength_; }
            void set_CommitQueueLength(std::uint64_t commitQueueLength) { commitQueueLength_ = commitQueueLength; }
            
            static std::string AddField(Common::TraceEvent & traceEvent, std::string const & name);

            void FillEventData(Common::TraceEventContext & context) const;
            void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;

        private:
            std::uint64_t commonQueueLength_;
            std::uint64_t queryQueueLength_;
            std::uint64_t failoverUnitQueueLength_;
            std::uint64_t commitQueueLength_;
            int commonQueueCompleted_;
            int queryQueueCompleted_;
            int failoverUnitQueueCompleted_;
            int commitQueueCompleted_;

            bool isUpgradingFabric_;
        };
    }
}
