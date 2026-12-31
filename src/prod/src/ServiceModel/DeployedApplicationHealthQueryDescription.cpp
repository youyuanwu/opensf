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

StringLiteral const TraceSource("DeployedApplicationHealthQueryDescription");

DeployedApplicationHealthQueryDescription::DeployedApplicationHealthQueryDescription()
    : applicationName_()
    , nodeName_()
    , healthPolicy_()
    , eventsFilter_()
    , deployedServicePackagesFilter_()
    , healthStatsFilter_()
{
}

DeployedApplicationHealthQueryDescription::DeployedApplicationHealthQueryDescription(
    Common::NamingUri && applicationName,
    std::wstring && nodeName,
    std::unique_ptr<ApplicationHealthPolicy> && healthPolicy)
    : applicationName_(std::move(applicationName))
    , nodeName_(std::move(nodeName))
    , healthPolicy_(std::move(healthPolicy))
    , eventsFilter_()
    , deployedServicePackagesFilter_()
    , healthStatsFilter_()
{
}

DeployedApplicationHealthQueryDescription::~DeployedApplicationHealthQueryDescription()
{
}

ErrorCode DeployedApplicationHealthQueryDescription::FromPublicApi(FABRIC_DEPLOYED_APPLICATION_HEALTH_QUERY_DESCRIPTION const & publicDeployedApplicationHealthQueryDescription)
{
    // ApplicationName
    {
        auto error = NamingUri::TryParse(
            publicDeployedApplicationHealthQueryDescription.ApplicationName,
            "ApplicationName",
            applicationName_);
        if (!error.IsSuccess())
        {
            return error;
        }
    }

    // NodeName
    {
        auto error = StringUtility::LpcwstrToWstring2(publicDeployedApplicationHealthQueryDescription.NodeName, false, nodeName_);
        if (!error.IsSuccess())
        {
            Trace.WriteInfo(TraceSource, "NodeName::FromPublicApi error: {0}", error);
            return error;
        }
    }

    // HealthPolicy
    if (publicDeployedApplicationHealthQueryDescription.HealthPolicy != nullptr)
    {
        ApplicationHealthPolicy appPolicy;
        auto error = appPolicy.FromPublicApi(*publicDeployedApplicationHealthQueryDescription.HealthPolicy);
        if (!error.IsSuccess())
        {
            Trace.WriteInfo(TraceSource, "HealthPolicy::FromPublicApi error: {0}", error);
            return error;
        }

        healthPolicy_ = std::make_unique<ApplicationHealthPolicy>(std::move(appPolicy));
    }

    // EventsFilter
    if (publicDeployedApplicationHealthQueryDescription.EventsFilter != nullptr)
    {
        HealthEventsFilter eventsFilter;
        auto error = eventsFilter.FromPublicApi(*publicDeployedApplicationHealthQueryDescription.EventsFilter);
        if (!error.IsSuccess())
        {
            Trace.WriteInfo(TraceSource, "EventsFilter::FromPublicApi error: {0}", error);
            return error;
        }

        eventsFilter_ = std::make_unique<HealthEventsFilter>(std::move(eventsFilter));
    }

    // DeployedServicePackagesFilter
    if (publicDeployedApplicationHealthQueryDescription.DeployedServicePackagesFilter != nullptr)
    {
        DeployedServicePackageHealthStatesFilter deployedServicePackagesFilter;
        auto error = deployedServicePackagesFilter.FromPublicApi(*publicDeployedApplicationHealthQueryDescription.DeployedServicePackagesFilter);
        if (!error.IsSuccess())
        {
            Trace.WriteInfo(TraceSource, "DeployedServicePackagesFilter::FromPublicApi error: {0}", error);
            return error;
        }

        deployedServicePackagesFilter_ = std::make_unique<DeployedServicePackageHealthStatesFilter>(std::move(deployedServicePackagesFilter));
    }

    if (publicDeployedApplicationHealthQueryDescription.Reserved != nullptr)
    {
        auto ex1 = static_cast<FABRIC_DEPLOYED_APPLICATION_HEALTH_QUERY_DESCRIPTION_EX1*>(publicDeployedApplicationHealthQueryDescription.Reserved);

        // DeployedApplicationHealthStatisticsFilter
        if (ex1->HealthStatisticsFilter != nullptr)
        {
            healthStatsFilter_ = std::make_unique<DeployedApplicationHealthStatisticsFilter>();
            auto error = healthStatsFilter_->FromPublicApi(*ex1->HealthStatisticsFilter);
            if (!error.IsSuccess())
            {
                Trace.WriteInfo(TraceSource, "HealthStatisticsFilter::FromPublicApi error: {0}", error);
                return error;
            }
        }
    }

    return ErrorCode::Success();
}

void DeployedApplicationHealthQueryDescription::SetQueryArguments(/* [in] */ QueryArgumentMap & argMap) const
{
    argMap.Insert(Query::QueryResourceProperties::Application::ApplicationName, applicationName_.Name);
    argMap.Insert(Query::QueryResourceProperties::Node::Name, nodeName_);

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

    if (deployedServicePackagesFilter_)
    {
        argMap.Insert(
            Query::QueryResourceProperties::Health::DeployedServicePackagesFilter,
            deployedServicePackagesFilter_->ToString());
    }

    if (healthStatsFilter_)
    {
        argMap.Insert(
            Query::QueryResourceProperties::Health::HealthStatsFilter,
            healthStatsFilter_->ToString());
    }
}

