// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/PerformanceCounterSet.h"
#include "Common/PerformanceProviderDefinition.h"
#include "ClusterManagerCounters.h"

import std;
import opensf.common.tracing;

using namespace std;
using namespace Common;
using namespace Management::ClusterManager;

INITIALIZE_COUNTER_SET(ClusterManagerPerformanceCounters);
INITIALIZE_COUNTER_SET(ImageBuilderPerformanceCounters);
