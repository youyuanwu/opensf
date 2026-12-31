// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
import opensf.servicemodel.naming;
import opensf.servicemodel.management;
#include "SystemMessageDeclarations.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Transport;
using namespace ServiceModel;
using namespace SystemServices;
using namespace ClientServerTransport;

GlobalWString UpgradeOrchestrationServiceTcpMessage::StartClusterConfigurationUpgradeAction = make_global<std::wstring>(L"StartClusterConfigurationUpgradeAction");
GlobalWString UpgradeOrchestrationServiceTcpMessage::GetClusterConfigurationUpgradeStatusAction = make_global<std::wstring>(L"GetClusterConfigurationUpgradeStatusAction");
GlobalWString UpgradeOrchestrationServiceTcpMessage::GetClusterConfigurationAction = make_global<std::wstring>(L"GetClusterConfigurationAction");
GlobalWString UpgradeOrchestrationServiceTcpMessage::GetUpgradesPendingApprovalAction = make_global<std::wstring>(L"GetUpgradesPendingApprovalAction");
GlobalWString UpgradeOrchestrationServiceTcpMessage::StartApprovedUpgradesAction = make_global<std::wstring>(L"StartApprovedUpgradesAction");
GlobalWString UpgradeOrchestrationServiceTcpMessage::GetUpgradeOrchestrationServiceStateAction = make_global<std::wstring>(L"GetUpgradeOrchestrationServiceStateAction");
GlobalWString UpgradeOrchestrationServiceTcpMessage::SetUpgradeOrchestrationServiceStateAction = make_global<std::wstring>(L"SetUpgradeOrchestrationServiceStateAction");

void UpgradeOrchestrationServiceTcpMessage::WrapForUpgradeOrchestrationService()
{
    ServiceRoutingAgentMessage::WrapForRoutingAgent(
        *this,
        ServiceTypeIdentifier(
            ServicePackageIdentifier(
                ApplicationIdentifier::FabricSystemAppId->ToString(),
                SystemServiceApplicationNameHelper::UpgradeOrchestrationServicePackageName),
            SystemServiceApplicationNameHelper::UpgradeOrchestrationServiceType));
}

const Actor::Enum UpgradeOrchestrationServiceTcpMessage::actor_ = Actor::UOS;
