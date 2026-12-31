// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.fabrictypes;
import opensf.servicemodel.health;

using namespace Common;
using namespace ServiceModel;

ApplicationUnhealthyEvaluation::ApplicationUnhealthyEvaluation(
    std::wstring const & applicationName,
    FABRIC_HEALTH_STATE aggregatedHealthState,
    std::vector<HealthEvaluation> && unhealthyEvaluations)
    : ApplicationAggregatedHealthState(
        applicationName,
        aggregatedHealthState)
    , unhealthyEvaluations_(std::move(unhealthyEvaluations))
{
}
