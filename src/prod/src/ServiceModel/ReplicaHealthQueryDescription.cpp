// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"
#include "Common/StringLiteral.h"
#include "ServiceModel/Query/QueryResourceProperties.h"

import std;
import opensf.common.error;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.servicemodel.health;

using namespace Common;
using namespace ServiceModel;

StringLiteral const TraceSource("ReplicaHealthQueryDescription");

ReplicaHealthQueryDescription::ReplicaHealthQueryDescription()
    : partitionId_(Guid::Empty())
    , replicaOrInstanceId_(opensf::invalid_replica_id)
    , healthPolicy_()
    , eventsFilter_()
{
}

ReplicaHealthQueryDescription::ReplicaHealthQueryDescription(
    Common::Guid partitionId,
    FABRIC_REPLICA_ID replicaOrInstanceId,
    std::unique_ptr<ApplicationHealthPolicy> && healthPolicy)
    : partitionId_(partitionId)
    , replicaOrInstanceId_(replicaOrInstanceId)
    , healthPolicy_(std::move(healthPolicy))
    , eventsFilter_()
{
}

ReplicaHealthQueryDescription::~ReplicaHealthQueryDescription()
{
}

ErrorCode ReplicaHealthQueryDescription::FromPublicApi(FABRIC_REPLICA_HEALTH_QUERY_DESCRIPTION const & publicReplicaHealthQueryDescription)
{
    partitionId_ = Guid(publicReplicaHealthQueryDescription.PartitionId);

    replicaOrInstanceId_ = publicReplicaHealthQueryDescription.ReplicaOrInstanceId;

    // HealthPolicy
    if (publicReplicaHealthQueryDescription.HealthPolicy != nullptr)
    {
        ApplicationHealthPolicy appPolicy;
        auto error = appPolicy.FromPublicApi(*publicReplicaHealthQueryDescription.HealthPolicy);
        if (!error.IsSuccess())
        {
            Trace.WriteInfo(TraceSource, "HealthPolicy::FromPublicApi error: {0}", error);
            return error;
        }

        healthPolicy_ = std::make_unique<ApplicationHealthPolicy>(std::move(appPolicy));
    }

    // EventsFilter
    if (publicReplicaHealthQueryDescription.EventsFilter != nullptr)
    {
        HealthEventsFilter eventsFilter;
        auto error = eventsFilter.FromPublicApi(*publicReplicaHealthQueryDescription.EventsFilter);
        if (!error.IsSuccess())
        {
            Trace.WriteInfo(TraceSource, "EventsFilter::FromPublicApi error: {0}", error);
            return error;
        }

        eventsFilter_ = std::make_unique<HealthEventsFilter>(std::move(eventsFilter));
    }

    return ErrorCode::Success();
}

void ReplicaHealthQueryDescription::SetQueryArguments(/* [in] */ QueryArgumentMap & argMap) const
{
    argMap.Insert(Query::QueryResourceProperties::Partition::PartitionId, wformatString(partitionId_));
    argMap.Insert(Query::QueryResourceProperties::Replica::ReplicaId, wformatString(replicaOrInstanceId_));

    if (healthPolicy_)
    {
        argMap.Insert(
            Query::QueryResourceProperties::Health::ApplicationHealthPolicy,
            healthPolicy_->ToString());
    }

    if (eventsFilter_)
    {
        argMap.Insert(
            Query::QueryResourceProperties::Health::EventsFilter,
            eventsFilter_->ToString());
    }
}
