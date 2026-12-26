// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/PerformanceCounterSet.h"
#include "Common/PerformanceProviderDefinition.h"
#include "Transport/PerfCounters.h"

using namespace Transport;
using namespace Common;
using namespace std;

INITIALIZE_COUNTER_SET(PerfCounters);
