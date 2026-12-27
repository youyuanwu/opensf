// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/PerformanceCounterSet.h"
#include "Common/PerformanceProviderDefinition.h"
#include "PerformanceCounters.h"

import std;

using namespace Reliability::FailoverManagerComponent;

INITIALIZE_COUNTER_SET(FailoverUnitCounters)
