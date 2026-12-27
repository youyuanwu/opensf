// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <sal.h>
#include "HealthEntityCacheMacros.h"

import std;
import opensf.common.tracing;
import opensf.healthmanager.entities;

using namespace Common;
using namespace Federation;
using namespace std;
using namespace Store;
using namespace Management::HealthManager;

DeployedApplicationsCache::DeployedApplicationsCache(
    Common::ComponentRoot const & root,
    __in HealthManagerReplica & healthManagerReplica)
    : HealthEntityCache(root, healthManagerReplica)
{
}

DeployedApplicationsCache::~DeployedApplicationsCache()
{
}

HEALTH_ENTITY_CACHE_ENTITY_TEMPLATED_METHODS_DEFINITIONS(DeployedApplicationsCache, DeployedApplicationHealthId, DeployedApplicationEntity, DeployedApplicationAttributesStoreData)

