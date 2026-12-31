// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"

import std;
import opensf.servicemodel.resourcemonitor;

using namespace Common;
using namespace Management::ResourceMonitor;

GlobalWString ResourceUsageReport::ResourceUsageReportAction = make_global<std::wstring>(L"ResourceUsageReportAction");

ResourceUsageReport::ResourceUsageReport(std::map<Reliability::PartitionId, ResourceUsage> && resourceUsageReports)
    : resourceUsageReports_(std::move(resourceUsageReports))
{
}

