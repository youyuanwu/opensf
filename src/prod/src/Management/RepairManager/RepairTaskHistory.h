// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>
#include "Common/TextTraceComponent.h"

namespace Management
{
    namespace RepairManager
    {
        class RepairTaskHistory
            : public Serialization::FabricSerializable
            , public Common::TextTraceComponent<Common::TraceTaskCodes::RepairManager>
        {
            DEFAULT_COPY_CONSTRUCTOR(RepairTaskHistory)
            DEFAULT_COPY_ASSIGNMENT(RepairTaskHistory)
        public:
            RepairTaskHistory();

            RepairTaskHistory(RepairTaskHistory &&);

            // TODO add for all if needed
            __declspec(property(get = get_PreparingHealthCheckStartTimestamp)) Common::DateTime const & PreparingHealthCheckStartTimestamp;
            Common::DateTime const & get_PreparingHealthCheckStartTimestamp() const { return preparingHealthCheckStartUtcTimestamp_; }

            __declspec(property(get = get_PreparingHealthCheckEndTimestamp)) Common::DateTime const & PreparingHealthCheckEndTimestamp;
            Common::DateTime const & get_PreparingHealthCheckEndTimestamp() const { return preparingHealthCheckEndUtcTimestamp_; }

            __declspec(property(get = get_RestoringHealthCheckStartTimestamp)) Common::DateTime const & RestoringHealthCheckStartTimestamp;
            Common::DateTime const & get_RestoringHealthCheckStartTimestamp() const { return restoringHealthCheckStartUtcTimestamp_; }

            __declspec(property(get = get_RestoringHealthCheckEndTimestamp)) Common::DateTime const & RestoringHealthCheckEndTimestamp;
            Common::DateTime const & get_RestoringHealthCheckEndTimestamp() const { return restoringHealthCheckEndUtcTimestamp_; }

            __declspec(property(get=get_CompletedUtcTimestamp)) Common::DateTime const & CompletedUtcTimestamp;
            Common::DateTime const & get_CompletedUtcTimestamp() const { return completedUtcTimestamp_; }

            Common::ErrorCode FromPublicApi(FABRIC_REPAIR_TASK_HISTORY const &);
            void ToPublicApi(/* [in] */ Common::ScopedHeap &, /* [out] */ FABRIC_REPAIR_TASK_HISTORY &) const;

            void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;

            void Initialize(RepairTaskState::Enum const & initialState);
            void SetTimestamps(RepairTaskState::Enum const & stateMask);

            void SetPreparingHealthCheckStartTimestamp(Common::DateTime const & value);
            void SetPreparingHealthCheckEndTimestamp(Common::DateTime const & value);
            void SetRestoringHealthCheckStartTimestamp(Common::DateTime const & value);
            void SetRestoringHealthCheckEndTimestamp(Common::DateTime const & value);

            FABRIC_FIELDS_11(createdUtcTimestamp_, claimedUtcTimestamp_, preparingUtcTimestamp_, approvedUtcTimestamp_, executingUtcTimestamp_, restoringUtcTimestamp_, completedUtcTimestamp_, preparingHealthCheckStartUtcTimestamp_, preparingHealthCheckEndUtcTimestamp_, restoringHealthCheckStartUtcTimestamp_, restoringHealthCheckEndUtcTimestamp_);

        private:

            static bool TrySetTimestamp(
                RepairTaskState::Enum const & stateMask,
                RepairTaskState::Enum const & matchState,
                Common::DateTime & target,
                Common::DateTime const & value);
            static bool TrySetHealthCheckTimestamp(Common::DateTime & target, Common::DateTime const & value);

            Common::DateTime createdUtcTimestamp_;
            Common::DateTime claimedUtcTimestamp_;
            Common::DateTime preparingUtcTimestamp_;
            Common::DateTime approvedUtcTimestamp_;
            Common::DateTime executingUtcTimestamp_;
            Common::DateTime restoringUtcTimestamp_;
            Common::DateTime completedUtcTimestamp_;
            Common::DateTime preparingHealthCheckStartUtcTimestamp_;
            Common::DateTime preparingHealthCheckEndUtcTimestamp_;
            Common::DateTime restoringHealthCheckStartUtcTimestamp_;
            Common::DateTime restoringHealthCheckEndUtcTimestamp_;

        public:
            static constexpr auto json_fields = std::tuple{
                "CreatedUtcTimestamp", Common::JsonWireMember<&RepairTaskHistory::createdUtcTimestamp_>{},
                "ClaimedUtcTimestamp", Common::JsonWireMember<&RepairTaskHistory::claimedUtcTimestamp_>{},
                "PreparingUtcTimestamp", Common::JsonWireMember<&RepairTaskHistory::preparingUtcTimestamp_>{},
                "ApprovedUtcTimestamp", Common::JsonWireMember<&RepairTaskHistory::approvedUtcTimestamp_>{},
                "ExecutingUtcTimestamp", Common::JsonWireMember<&RepairTaskHistory::executingUtcTimestamp_>{},
                "RestoringUtcTimestamp", Common::JsonWireMember<&RepairTaskHistory::restoringUtcTimestamp_>{},
                "CompletedUtcTimestamp", Common::JsonWireMember<&RepairTaskHistory::completedUtcTimestamp_>{},
                "PreparingHealthCheckStartUtcTimestamp", Common::JsonWireMember<&RepairTaskHistory::preparingHealthCheckStartUtcTimestamp_>{},
                "PreparingHealthCheckEndUtcTimestamp", Common::JsonWireMember<&RepairTaskHistory::preparingHealthCheckEndUtcTimestamp_>{},
                "RestoringHealthCheckStartUtcTimestamp", Common::JsonWireMember<&RepairTaskHistory::restoringHealthCheckStartUtcTimestamp_>{},
                "RestoringHealthCheckEndUtcTimestamp", Common::JsonWireMember<&RepairTaskHistory::restoringHealthCheckEndUtcTimestamp_>{}};
        };
    }
}
