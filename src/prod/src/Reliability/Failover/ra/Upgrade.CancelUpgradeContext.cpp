// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Upgrade.StateTypes.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Federation;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Reliability::ReconfigurationAgentComponent::Upgrade;

CancelFabricUpgradeContext::CancelFabricUpgradeContext(
    ServiceModel::FabricUpgradeSpecification && upgradeSpecification, 
    ReconfigurationAgent & ra)
:  ICancelUpgradeContext(upgradeSpecification.InstanceId),
   upgradeSpecification_(std::move(upgradeSpecification)),
   ra_(ra)
{
}

ICancelUpgradeContextSPtr CancelFabricUpgradeContext::Create(ServiceModel::FabricUpgradeSpecification && upgradeSpecification, ReconfigurationAgent & ra)
{
    return std::make_shared<CancelFabricUpgradeContext>(std::move(upgradeSpecification), ra);
}

void CancelFabricUpgradeContext::SendReply()
{
    Common::FabricVersionInstance inst(upgradeSpecification_.Version, upgradeSpecification_.InstanceId);
    NodeFabricUpgradeReplyMessageBody reply(inst);
    ra_.FMTransportObj.SendCancelFabricUpgradeReplyMessage(L"", reply);
}

CancelApplicationUpgradeContext::CancelApplicationUpgradeContext(UpgradeDescription && upgradeDescription, ReconfigurationAgent & ra)
: ICancelUpgradeContext(upgradeDescription.InstanceId),
  upgradeDescription_(std::move(upgradeDescription)),
  ra_(ra)
{
}

ICancelUpgradeContextSPtr CancelApplicationUpgradeContext::Create(UpgradeDescription && upgradeDescription, ReconfigurationAgent & ra)
{
    return std::make_shared<CancelApplicationUpgradeContext>(std::move(upgradeDescription), ra);
}

void CancelApplicationUpgradeContext::SendReply()
{
    std::vector<FailoverUnitInfo> dropped, up;
    NodeUpgradeReplyMessageBody reply(upgradeDescription_.Specification, std::move(dropped), std::move(up));
    ra_.FMTransportObj.SendCancelApplicationUpgradeReplyMessage(L"", reply);
}
