// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Federation
{
    class JoinLockManager : public Common::TextTraceComponent<Common::TraceTaskCodes::JoinLock>
    {
        DENY_COPY(JoinLockManager);

    public:
        JoinLockManager(SiteNode & site);

        void LockRequestHandler(/* [in] */ Transport::Message & message, OneWayReceiverContext & oneWayReceiverContext);
        void LockRenewHandler(/* [in] */ Transport::Message & message, OneWayReceiverContext & oneWayReceiverContext);
        void LockReleaseHandler(/* [in] */ Transport::Message & message, OneWayReceiverContext & oneWayReceiverContext);
        void UnlockHandler(/* [in] */ Transport::Message & message, OneWayReceiverContext & oneWayReceiverContext);

        void AddThrottleHeaderIfNeeded(/* [in] */ Transport::Message & message, NodeId id);
        void ResetLock();

    private:
        bool ReleaseLock(std::int64_t lockId, NodeInstance const & from);

        void AddCompeting(NodeId id, Common::TimeSpan timeout);
        void RemoveCompeting(NodeId id);
        void RefreshCompeting(NodeIdRange const & range);
        void CheckWaitingList();
        void ScheduleNextCheck();
        bool ProcessWaitingList();

        SiteNode & site_;
        RWLOCK(Federation.JoinLockManager, lock_);

        NodeInstance owner_;
        std::int64_t lockId_;
        std::map<NodeId, Common::StopwatchTime> competing_;
        std::map<NodeId, Common::StopwatchTime> waiting_;
    };
}
