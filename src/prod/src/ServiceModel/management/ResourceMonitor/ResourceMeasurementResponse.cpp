// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.servicemodel.resourcemonitor;

using namespace Common;
using namespace Management::ResourceMonitor;

ResourceMeasurementResponse::ResourceMeasurementResponse(std::map<std::wstring, ResourceMeasurement> && resourceMeasurementResponse)
    : resourceMeasurementResponse_(std::move(resourceMeasurementResponse))
{
}

