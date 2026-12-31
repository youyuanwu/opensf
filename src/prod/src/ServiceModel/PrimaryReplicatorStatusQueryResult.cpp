// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "ServiceModel/PublicApiHelper.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.fabrictypes.internal;
import opensf.servicemodel.query;

using namespace Common;
using namespace ServiceModel;

ReplicatorStatusQueryResultSPtr PrimaryReplicatorStatusQueryResult::Create(
      std::shared_ptr<ReplicatorQueueStatus> && replicationQueueStatus,
      std::vector<RemoteReplicatorStatus> && remoteReplicators)
{
    auto result = std::shared_ptr<PrimaryReplicatorStatusQueryResult>(
        new PrimaryReplicatorStatusQueryResult(
            std::move(replicationQueueStatus),
            std::move(remoteReplicators)));

    return std::move(result);
}

PrimaryReplicatorStatusQueryResult::PrimaryReplicatorStatusQueryResult()
    : ReplicatorStatusQueryResult(FABRIC_REPLICA_ROLE_UNKNOWN)
    , replicationQueueStatus_()
    , remoteReplicators_()
{
}

PrimaryReplicatorStatusQueryResult::PrimaryReplicatorStatusQueryResult(
    std::shared_ptr<ReplicatorQueueStatus> && replicationQueueStatus,
    std::vector<RemoteReplicatorStatus> && remoteReplicators)
    : ReplicatorStatusQueryResult(FABRIC_REPLICA_ROLE_PRIMARY)
    , replicationQueueStatus_(std::move(replicationQueueStatus))
    , remoteReplicators_(std::move(remoteReplicators))
{
}

PrimaryReplicatorStatusQueryResult::PrimaryReplicatorStatusQueryResult(PrimaryReplicatorStatusQueryResult && other)
    : ReplicatorStatusQueryResult(std::move(other))
    , replicationQueueStatus_(std::move(other.replicationQueueStatus_))
    , remoteReplicators_(std::move(other.remoteReplicators_))
{
}

PrimaryReplicatorStatusQueryResult & PrimaryReplicatorStatusQueryResult::operator=(PrimaryReplicatorStatusQueryResult && other)
{
    if (this != &other)
    {
        this->replicationQueueStatus_ = std::move(other.replicationQueueStatus_);
        this->remoteReplicators_ = std::move(other.remoteReplicators_);

        ReplicatorStatusQueryResult::operator=(std::move(other));
    }

    return *this;
}

ErrorCode PrimaryReplicatorStatusQueryResult::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_REPLICATOR_STATUS_QUERY_RESULT & publicResult) const
{
    ErrorCode ec;

    if (this->replicationQueueStatus_ != nullptr)
    {
        auto queueStatus = heap.AddItem<FABRIC_REPLICATOR_QUEUE_STATUS>();
        ec = this->replicationQueueStatus_->ToPublicApi(heap, *queueStatus);

        if (ec.IsSuccess())
        {
            auto list = heap.AddItem<FABRIC_REMOTE_REPLICATOR_STATUS_LIST>();
            ec = PublicApiHelper::ToPublicApiList<RemoteReplicatorStatus, FABRIC_REMOTE_REPLICATOR_STATUS, FABRIC_REMOTE_REPLICATOR_STATUS_LIST>(heap, this->remoteReplicators_, *list);

            if (ec.IsSuccess())
            {
                auto primaryResult = heap.AddItem<FABRIC_PRIMARY_REPLICATOR_STATUS_QUERY_RESULT>();
                primaryResult->RemoteReplicators = list.GetRawPointer();
                primaryResult->ReplicationQueueStatus = queueStatus.GetRawPointer();

                publicResult.Role = this->role_;
                publicResult.Value = primaryResult.GetRawPointer();
            }
        }
    }
    else 
    {
        ec = ErrorCodeValue::InvalidArgument;
    }

    return ec;
}

ErrorCode PrimaryReplicatorStatusQueryResult::FromPublicApi(
    /* [in] */ FABRIC_REPLICATOR_STATUS_QUERY_RESULT const & publicResult)
{
    if (publicResult.Value == nullptr ||
        publicResult.Role != FABRIC_REPLICA_ROLE_PRIMARY)
    {
        return ErrorCodeValue::InvalidArgument;
    }

    ErrorCode ec;
    auto primaryStatus = reinterpret_cast<FABRIC_PRIMARY_REPLICATOR_STATUS_QUERY_RESULT*>(publicResult.Value);

    this->replicationQueueStatus_ = std::make_shared<ReplicatorQueueStatus>();
    ec = this->replicationQueueStatus_->FromPublicApi(*primaryStatus->ReplicationQueueStatus);

    if (ec.IsSuccess())
    {
        ec = PublicApiHelper::FromPublicApiList(primaryStatus->RemoteReplicators, this->remoteReplicators_);
    }

    if (!ec.IsSuccess())
    {
        this->role_ = FABRIC_REPLICA_ROLE_UNKNOWN;
        this->replicationQueueStatus_.reset();
        this->remoteReplicators_.clear();
    }
    else
    {
        this->role_ = publicResult.Role;
    }

    return ec;
}

void PrimaryReplicatorStatusQueryResult::WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const
{
    w.Write(ToString());
}

std::wstring PrimaryReplicatorStatusQueryResult::ToString() const
{
    return wformatString("ReplicationQueueStatus = {0}, RemoteReplicatorsCount = {1}",
        this->replicationQueueStatus_->ToString(),
        this->remoteReplicators_.size());
}
