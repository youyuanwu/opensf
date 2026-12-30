//------------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation. All rights reserved.
//------------------------------------------------------------------------------

#include "Common/ErrorCodeValue.h"
#include "Common/IntegerTypes.h"
#include "Common/macro.h"

import std;
import opensf.clustermanager.rollout;

#include "IApplicationDeploymentTypeNameVersionGenerator.h"
#include "ContainerGroupAppTypeNameVersionGenerator.h"

using namespace std;
using namespace Common;
using namespace Management::ClusterManager;

ErrorCode ContainerGroupAppTypeNameVersionGenerator::GetTypeNameAndVersion(
    Store::StoreTransaction const & storeTx,
    NamingUri const &,
    /* [out] */ ServiceModelTypeName & typeName,
    /* [out] */ ServiceModelVersion & typeVersion)
{
    StoreDataSingleInstanceDeploymentCounter deploymentInstanceCounter;

    return deploymentInstanceCounter.GetSingleInstanceDeploymentTypeNameAndVersion(storeTx, typeName, typeVersion);
}

ErrorCode ContainerGroupAppTypeNameVersionGenerator::GetNextVersion(
    Store::StoreTransaction const &,
    wstring const &,
    ServiceModelVersion const & currentTypeVersion,
    /* [out] */ ServiceModelVersion & typeVersion)
{
    uint64 currentVersion = 0;
    ErrorCode error = StoreDataSingleInstanceDeploymentCounter::GetVersionNumber(currentTypeVersion, &currentVersion);
    if (!error.IsSuccess())
    {
        return error;
    }

    typeVersion = StoreDataSingleInstanceDeploymentCounter::GenerateServiceModelVersion(currentVersion + 1);

    return ErrorCodeValue::Success;
}
