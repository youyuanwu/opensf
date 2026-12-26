//------------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation. All rights reserved.
//------------------------------------------------------------------------------

#include "Common/FabricSerialization.h"
#include "Common/macro.h"
#include "ServiceModel/RollingUpgradeMode.h"
#include "ServiceModel/UpgradeType.h"

import std;
import opensf.servicemodel.modelv2;
import opensf.servicemodel.upgrades;

#include "ServiceModel/SingleInstanceApplicationUpgradeDescription.h"

using namespace std;
using namespace Common;
using namespace ServiceModel;

SingleInstanceApplicationUpgradeDescription::SingleInstanceApplicationUpgradeDescription(
    wstring && deploymentName,
    wstring && applicationName,
    UpgradeType::Enum upgradeType,
    RollingUpgradeMode::Enum upgradeMode,
    bool const forceRestart,
    RollingUpgradeMonitoringPolicy && monitoringPolicy,
    bool const isHealthPolicyValid,
    ApplicationHealthPolicy && applicationHealthPolicy,
    TimeSpan const & replicaSetCheckTimeout,
    ModelV2::ApplicationDescription const & targetApplicationDescription)
    : SingleInstanceDeploymentUpgradeDescription(
        move(deploymentName),
        move(applicationName),
        upgradeType,
        upgradeMode,
        forceRestart,
        move(monitoringPolicy),
        isHealthPolicyValid,
        move(applicationHealthPolicy),
        replicaSetCheckTimeout)
    , TargetApplicationDescription(targetApplicationDescription)
{
}
