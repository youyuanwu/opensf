//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#include "Common/StringLiteral.h"

import std;
import opensf.common.tracing;
import opensf.fabrictypes.internal;
import opensf.servicemodel.query;

using namespace std;
using namespace Common;
using namespace ServiceModel;

StringLiteral const TraceContext("SingleInstanceDeploymentQueryDescription");

SingleInstanceDeploymentQueryDescription::SingleInstanceDeploymentQueryDescription()
    : deploymentNameFilter_()
    , deploymentTypeFilter_(FABRIC_SINGLE_INSTANCE_DEPLOYMENT_TYPE_FILTER_DEFAULT)
    , continuationToken_()
    , maxResults_(0)
{
}

SingleInstanceDeploymentQueryDescription::SingleInstanceDeploymentQueryDescription(
    wstring const & deploymentNameFilter)
    : deploymentNameFilter_(deploymentNameFilter)
    , deploymentTypeFilter_(FABRIC_SINGLE_INSTANCE_DEPLOYMENT_TYPE_FILTER_DEFAULT)
    , continuationToken_()
    , maxResults_(0)
{
}

SingleInstanceDeploymentQueryDescription::SingleInstanceDeploymentQueryDescription(
    std::uint32_t const deploymentTypeFilter)
    : deploymentNameFilter_()
    , deploymentTypeFilter_(deploymentTypeFilter)
    , continuationToken_()
    , maxResults_(0)
{
}

SingleInstanceDeploymentQueryDescription::SingleInstanceDeploymentQueryDescription(
    std::uint32_t const deploymentTypeFilter,
    wstring && continuationToken,
    std::int64_t maxResults)
    : deploymentNameFilter_()
    , deploymentTypeFilter_(deploymentTypeFilter)
    , continuationToken_(move(continuationToken))
    , maxResults_(maxResults)
{
}
