// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <sal.h>
#include "Common/ComponentRoot.h"

import std;
import opensf.servicemodel.chaos;

#include "api/definitions/IChaosReportResult.h"
#include "ChaosReportResult.h"

using namespace std;
using namespace Management::FaultAnalysisService;
using namespace Client;

ChaosReportResult::ChaosReportResult(
    shared_ptr<ChaosReport> && report)
    : chaosReport_(move(report))
{
}

shared_ptr<ChaosReport> const & ChaosReportResult::GetChaosReport()
{
    return chaosReport_;
}
