// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"
#include "Common/StringLiteral.h"
#include "ServiceModel/Query/QueryResourceProperties.h"

import std;
import opensf.common.error;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.servicemodel.health;

using namespace Common;
using namespace ServiceModel;

StringLiteral const TraceSource("NodeHealthQueryDescription");

NodeHealthQueryDescription::NodeHealthQueryDescription()
    : nodeName_()
    , healthPolicy_()
    , eventsFilter_()
{
}

NodeHealthQueryDescription::NodeHealthQueryDescription(
    std::wstring && nodeName,
    std::unique_ptr<ClusterHealthPolicy> && healthPolicy)
    : nodeName_(std::move(nodeName))
    , healthPolicy_(std::move(healthPolicy))
    , eventsFilter_()
{
}

NodeHealthQueryDescription::~NodeHealthQueryDescription()
{
}

ErrorCode NodeHealthQueryDescription::FromPublicApi(FABRIC_NODE_HEALTH_QUERY_DESCRIPTION const & publicNodeHealthQueryDescription)
{
    // NodeName
    {
        auto error = StringUtility::LpcwstrToWstring2(publicNodeHealthQueryDescription.NodeName, false, nodeName_);
        if (!error.IsSuccess())
        {
            Trace.WriteInfo(TraceSource, "NodeName::FromPublicApi error: {0}", error);
            return error;
        }
    }

    // HealthPolicy
    if (publicNodeHealthQueryDescription.HealthPolicy != nullptr)
    {
        ClusterHealthPolicy clusterPolicy;
        auto error = clusterPolicy.FromPublicApi(*publicNodeHealthQueryDescription.HealthPolicy);
        if (!error.IsSuccess())
        {
            Trace.WriteInfo(TraceSource, "HealthPolicy::FromPublicApi error: {0}", error);
            return error;
        }

        healthPolicy_ = std::make_unique<ClusterHealthPolicy>(std::move(clusterPolicy));
    }

    // EventsFilter
    if (publicNodeHealthQueryDescription.EventsFilter != nullptr)
    {
        HealthEventsFilter eventsFilter;
        auto error = eventsFilter.FromPublicApi(*publicNodeHealthQueryDescription.EventsFilter);
        if (!error.IsSuccess())
        {
            Trace.WriteInfo(TraceSource, "EventsFilter::FromPublicApi error: {0}", error);
            return error;
        }

        eventsFilter_ = std::make_unique<HealthEventsFilter>(std::move(eventsFilter));
    }

    return ErrorCode::Success();
}


void NodeHealthQueryDescription::SetQueryArguments(/* [in] */ QueryArgumentMap & argMap) const
{
    argMap.Insert(Query::QueryResourceProperties::Node::Name, nodeName_);

    if (healthPolicy_)
    {
        argMap.Insert(
            Query::QueryResourceProperties::Health::ClusterHealthPolicy,
            healthPolicy_->ToString());
    }

    if (eventsFilter_)
    {
        argMap.Insert(
            Query::QueryResourceProperties::Health::EventsFilter,
            eventsFilter_->ToString());
    }
}


