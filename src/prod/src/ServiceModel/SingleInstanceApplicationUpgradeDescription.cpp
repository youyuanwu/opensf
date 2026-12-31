//------------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation. All rights reserved.
//------------------------------------------------------------------------------

#include "Common/FabricSerialization.h"
#include "Common/macro.h"

import std;
import opensf.servicemodel.modelv2;
import opensf.servicemodel.upgrades;

#include "ServiceModel/SingleInstanceApplicationUpgradeDescription.h"

using namespace Common;
using namespace ServiceModel;

SingleInstanceApplicationUpgradeDescription::SingleInstanceApplicationUpgradeDescription(
    std::wstring && deploymentName,
    std::wstring && applicationName,
    UpgradeType::Enum upgradeType,
    RollingUpgradeMode::Enum upgradeMode,
    bool const forceRestart,
    RollingUpgradeMonitoringPolicy && monitoringPolicy,
    bool const isHealthPolicyValid,
    ApplicationHealthPolicy && applicationHealthPolicy,
    TimeSpan const & replicaSetCheckTimeout,
    ModelV2::ApplicationDescription const & targetApplicationDescription)
    : SingleInstanceDeploymentUpgradeDescription(
        std::move(deploymentName),
        std::move(applicationName),
        upgradeType,
        upgradeMode,
        forceRestart,
        std::move(monitoringPolicy),
        isHealthPolicyValid,
        std::move(applicationHealthPolicy),
        replicaSetCheckTimeout)
    , TargetApplicationDescription(targetApplicationDescription)
{
}
