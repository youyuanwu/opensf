//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#include "Common/StringLiteral.h"
#include "Common/Win32Types.h"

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
    Common::Win32ULong const deploymentTypeFilter)
    : deploymentNameFilter_()
    , deploymentTypeFilter_(deploymentTypeFilter)
    , continuationToken_()
    , maxResults_(0)
{
}

SingleInstanceDeploymentQueryDescription::SingleInstanceDeploymentQueryDescription(
    Common::Win32ULong const deploymentTypeFilter,
    wstring && continuationToken,
    int64 maxResults)
    : deploymentNameFilter_()
    , deploymentTypeFilter_(deploymentTypeFilter)
    , continuationToken_(move(continuationToken))
    , maxResults_(maxResults)
{
}
