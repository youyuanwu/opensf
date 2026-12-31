// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/DateTimeInterop.h"
#include "Common/ScopedHeap.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.fabrictypes;
import opensf.servicemodel.query;

using namespace Common;
using namespace ServiceModel;


ReplicatorStatusQueryResultSPtr SecondaryReplicatorStatusQueryResult::Create(
    ReplicatorQueueStatusSPtr && replicationQueueStatus,
    Common::DateTime && lastReplicationOperationReceivedTime,
    bool isInBuild,
    ReplicatorQueueStatusSPtr && copyQueueStatus,
    Common::DateTime && lastCopyOperationReceivedTime,
    Common::DateTime && lastAcknowledgementSentTime)
{
    auto result = std::shared_ptr<SecondaryReplicatorStatusQueryResult>(
        new SecondaryReplicatorStatusQueryResult(
            std::move(replicationQueueStatus),
            std::move(lastReplicationOperationReceivedTime),
            isInBuild,
            std::move(copyQueueStatus),
            std::move(lastCopyOperationReceivedTime),
            std::move(lastAcknowledgementSentTime)));

    return std::move(result);
}
         
SecondaryReplicatorStatusQueryResult::SecondaryReplicatorStatusQueryResult()
    : ReplicatorStatusQueryResult(FABRIC_REPLICA_ROLE_UNKNOWN)
    , replicationQueueStatus_()
    , lastReplicationOperationReceivedTime_(DateTime::Zero)
    , isInBuild_(false)
    , copyQueueStatus_()
    , lastCopyOperationReceivedTime_(DateTime::Zero)
    , lastAcknowledgementSentTime_(DateTime::Zero)
{
}

SecondaryReplicatorStatusQueryResult::SecondaryReplicatorStatusQueryResult(
    ReplicatorQueueStatusSPtr && replicationQueueStatus,
    DateTime && lastReplicationOperationReceivedTime,
    bool isInBuild,
    ReplicatorQueueStatusSPtr && copyQueueStatus,
    DateTime && lastCopyOperationReceivedTime,
    DateTime && lastAcknowledgementSentTime)
    : ReplicatorStatusQueryResult(FABRIC_REPLICA_ROLE_UNKNOWN)
    , replicationQueueStatus_(std::move(replicationQueueStatus))
    , lastReplicationOperationReceivedTime_(std::move(lastReplicationOperationReceivedTime))
    , isInBuild_(isInBuild)
    , copyQueueStatus_(std::move(copyQueueStatus))
    , lastCopyOperationReceivedTime_(std::move(lastCopyOperationReceivedTime))
    , lastAcknowledgementSentTime_(std::move(lastAcknowledgementSentTime))
{
    if (isInBuild_)
    {
        this->role_ = FABRIC_REPLICA_ROLE_IDLE_SECONDARY;
    }
    else
    {
        this->role_ = FABRIC_REPLICA_ROLE_ACTIVE_SECONDARY;
    }
}

SecondaryReplicatorStatusQueryResult::SecondaryReplicatorStatusQueryResult(SecondaryReplicatorStatusQueryResult && other)
    : ReplicatorStatusQueryResult(std::move(other))
    , replicationQueueStatus_(std::move(other.replicationQueueStatus_))
    , lastReplicationOperationReceivedTime_(std::move(other.lastReplicationOperationReceivedTime_))
    , isInBuild_(other.isInBuild_)
    , copyQueueStatus_(std::move(other.copyQueueStatus_))
    , lastCopyOperationReceivedTime_(std::move(other.lastCopyOperationReceivedTime_))
    , lastAcknowledgementSentTime_(std::move(other.lastAcknowledgementSentTime_))
{
}

SecondaryReplicatorStatusQueryResult const & SecondaryReplicatorStatusQueryResult::operator = (SecondaryReplicatorStatusQueryResult && other)
{
    if (this != &other)
    {
        this->replicationQueueStatus_ = std::move(other.replicationQueueStatus_);
        this->lastReplicationOperationReceivedTime_ = std::move(other.lastReplicationOperationReceivedTime_);
        this->isInBuild_ = other.isInBuild_;
        this->copyQueueStatus_ = std::move(other.copyQueueStatus_);
        this->lastCopyOperationReceivedTime_ = std::move(other.lastCopyOperationReceivedTime_);
        this->lastAcknowledgementSentTime_ = std::move(other.lastAcknowledgementSentTime_);

        ReplicatorStatusQueryResult::operator=(std::move(other));
    }

    return *this;
}

ErrorCode SecondaryReplicatorStatusQueryResult::ToPublicApi(
    /* [in] */ ScopedHeap & heap,
    /* [out] */ FABRIC_REPLICATOR_STATUS_QUERY_RESULT & publicResult) const
{
    ErrorCode ec;

    if (this->replicationQueueStatus_ != nullptr &&
        this->copyQueueStatus_ != nullptr)
    {
        auto result1 = heap.AddItem<FABRIC_REPLICATOR_QUEUE_STATUS>();
        ec = this->replicationQueueStatus_->ToPublicApi(heap, *result1);

        if (ec.IsSuccess())
        {
            auto result2 = heap.AddItem<FABRIC_REPLICATOR_QUEUE_STATUS>();
            ec = this->copyQueueStatus_->ToPublicApi(heap, *result2);

            if (ec.IsSuccess())
            {
                auto secondaryResult = heap.AddItem<FABRIC_SECONDARY_REPLICATOR_STATUS_QUERY_RESULT>();
                secondaryResult->ReplicationQueueStatus = result1.GetRawPointer();
                secondaryResult->CopyQueueStatus = result2.GetRawPointer();

                secondaryResult->LastReplicationOperationReceivedTimeUtc = Common::DateTimeInterop::ToFileTime(this->lastReplicationOperationReceivedTime_);
                secondaryResult->LastCopyOperationReceivedTimeUtc = Common::DateTimeInterop::ToFileTime(this->lastCopyOperationReceivedTime_);
                secondaryResult->LastAcknowledgementSentTimeUtc = Common::DateTimeInterop::ToFileTime(this->lastAcknowledgementSentTime_);
                secondaryResult->IsInBuild = this->isInBuild_;

                publicResult.Role = this->role_;
                publicResult.Value = secondaryResult.GetRawPointer();
            }
        }
    }
    else 
    {
        ec = ErrorCodeValue::InvalidArgument;
    }
    
    return ec;
}

ErrorCode SecondaryReplicatorStatusQueryResult::FromPublicApi(
    /* [in] */ FABRIC_REPLICATOR_STATUS_QUERY_RESULT const & publicResult)
{
    if (publicResult.Value == nullptr)
    {
        return ErrorCodeValue::InvalidArgument;
    }

    if (publicResult.Role != FABRIC_REPLICA_ROLE_ACTIVE_SECONDARY &&
        publicResult.Role != FABRIC_REPLICA_ROLE_IDLE_SECONDARY)
    {
        return ErrorCodeValue::InvalidArgument;
    }

    auto secondaryStatus = reinterpret_cast<FABRIC_SECONDARY_REPLICATOR_STATUS_QUERY_RESULT*>(publicResult.Value);

    if (secondaryStatus->CopyQueueStatus == nullptr ||
        secondaryStatus->ReplicationQueueStatus == nullptr)
    {
        return ErrorCodeValue::InvalidArgument;
    }

    ErrorCode ec;

    this->copyQueueStatus_ = std::make_shared<ReplicatorQueueStatus>();
    ec = this->copyQueueStatus_->FromPublicApi(*secondaryStatus->CopyQueueStatus);
    
    if (ec.IsSuccess())
    {
        this->replicationQueueStatus_ = std::make_shared<ReplicatorQueueStatus>();
        ec = this->replicationQueueStatus_->FromPublicApi(*secondaryStatus->ReplicationQueueStatus);
    }

    if (!ec.IsSuccess())
    {
        this->role_ = FABRIC_REPLICA_ROLE_UNKNOWN;
        this->copyQueueStatus_.reset();
        this->replicationQueueStatus_.reset();
    }
    else
    {
        this->role_ = publicResult.Role;
        this->isInBuild_ = secondaryStatus->IsInBuild ? true : false;
        this->lastAcknowledgementSentTime_ = Common::DateTimeInterop::FromFileTime(secondaryStatus->LastAcknowledgementSentTimeUtc);
        this->lastCopyOperationReceivedTime_ = Common::DateTimeInterop::FromFileTime(secondaryStatus->LastCopyOperationReceivedTimeUtc);
        this->lastReplicationOperationReceivedTime_ = Common::DateTimeInterop::FromFileTime(secondaryStatus->LastReplicationOperationReceivedTimeUtc);
    }

    return ec;
}

void SecondaryReplicatorStatusQueryResult::WriteTo(TextWriter& w, FormatOptions const &) const
{
    w.Write(ToString());
}

std::wstring SecondaryReplicatorStatusQueryResult::ToString() const
{
    return wformatString(
        "ReplicationQueueStatus = '{0}', LastReplicationOperationReceivedTimeUtc = '{1}', IsInBuild = '{2}', CopyQueueStatus = '{3}', LastCopyOperationReceivedTime = '{4}', LastAcknowledgementSentTime = '{5}'",
       replicationQueueStatus_->ToString(), lastReplicationOperationReceivedTime_, isInBuild_, copyQueueStatus_->ToString(), lastCopyOperationReceivedTime_, lastAcknowledgementSentTime_);
}
