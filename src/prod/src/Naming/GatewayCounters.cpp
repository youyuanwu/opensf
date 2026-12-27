// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/PerformanceCounterSet.h"
#include "Common/PerformanceProviderDefinition.h"
#include "GatewayCounters.h"

import std;
import opensf.common.formatting;

using namespace std;
using namespace Common;
using namespace Naming;

INITIALIZE_COUNTER_SET(GatewayPerformanceCounters);
