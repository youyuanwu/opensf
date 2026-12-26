// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceModel/reliability/failover/VersionedConsistencyUnitId.h"
#include "Common/FabricSerializer.h" // IWYU pragma: keep
#include "Common/SizeEstimatorHelper.h"
 
using namespace Reliability;

INITIALIZE_SIZE_ESTIMATION(VersionedConsistencyUnitId)
