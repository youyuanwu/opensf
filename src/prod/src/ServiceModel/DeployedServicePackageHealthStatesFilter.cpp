// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.error;
import opensf.common.json;
import opensf.fabrictypes;
import opensf.servicemodel.health;

using namespace Common;
using namespace ServiceModel;

DeployedServicePackageHealthStatesFilter::DeployedServicePackageHealthStatesFilter()
    : healthStateFilter_(0)
{
}

DeployedServicePackageHealthStatesFilter::DeployedServicePackageHealthStatesFilter(HealthStateFilterMask healthStateFilter)
    : healthStateFilter_(healthStateFilter)
{
}

DeployedServicePackageHealthStatesFilter::~DeployedServicePackageHealthStatesFilter()
{
}

bool DeployedServicePackageHealthStatesFilter::IsRespected(FABRIC_HEALTH_STATE healthState) const
{
    return HealthStateFilterHelper::StateRespectsFilter(healthStateFilter_, healthState);
}

ErrorCode DeployedServicePackageHealthStatesFilter::FromPublicApi(FABRIC_DEPLOYED_SERVICE_PACKAGE_HEALTH_STATES_FILTER const & publicDeployedServicePackageHealthStatesFilter)
{
    healthStateFilter_ = publicDeployedServicePackageHealthStatesFilter.HealthStateFilter;

    return ErrorCode::Success();
}

std::wstring DeployedServicePackageHealthStatesFilter::ToString() const
{
    std::wstring objectString;
    auto error = opensf::serialize_json(const_cast<DeployedServicePackageHealthStatesFilter&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return std::wstring();
    }

    return objectString;
}

ErrorCode DeployedServicePackageHealthStatesFilter::FromString(
    std::wstring const & str,
    /* [out] */ DeployedServicePackageHealthStatesFilter & filter)
{
    return opensf::deserialize_json(filter, str);
}

