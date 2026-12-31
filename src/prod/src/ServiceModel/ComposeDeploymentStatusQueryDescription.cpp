// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FormatHandler.h"
#include "Common/StringLiteral.h"
#include "Common/StringResource.h"
#include "Common/StringUtility.h"
#include "inc/resourceids.h"

import std;
import opensf.common.error;
import opensf.common.tracing;
import opensf.fabrictypes.internal;
import opensf.servicemodel.query;

using namespace ServiceModel;
using namespace Common;

StringLiteral const TraceComponent("ComposeDeploymentStatusQueryDescription");

ComposeDeploymentStatusQueryDescription::ComposeDeploymentStatusQueryDescription()
    : deploymentNameFilter_()
    , continuationToken_()
    , maxResults_(0)
{
}

ComposeDeploymentStatusQueryDescription::ComposeDeploymentStatusQueryDescription(
    std::wstring && continuationToken,
    std::int64_t maxResults)
    : deploymentNameFilter_()
    , continuationToken_(std::move(continuationToken))
    , maxResults_(maxResults)
{
}

ComposeDeploymentStatusQueryDescription::ComposeDeploymentStatusQueryDescription(
    std::wstring && deploymentNameFilter,
    std::wstring && continuationToken)
    : deploymentNameFilter_(std::move(deploymentNameFilter))
    , continuationToken_(std::move(continuationToken))
    , maxResults_(0)
{
}

ErrorCode ComposeDeploymentStatusQueryDescription::FromPublicApi(FABRIC_COMPOSE_DEPLOYMENT_STATUS_QUERY_DESCRIPTION const & queryDescription)
{
    TRY_PARSE_PUBLIC_STRING_ALLOW_NULL(queryDescription.DeploymentNameFilter, deploymentNameFilter_);

    TRY_PARSE_PUBLIC_STRING_ALLOW_NULL(queryDescription.ContinuationToken, continuationToken_);

    maxResults_ = queryDescription.MaxResults;

    return ErrorCodeValue::Success;
}
