// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
import opensf.servicemodel.naming;
import opensf.servicemodel.upgrades;
import opensf.servicemodel.manifest;
import opensf.servicemodel.modelv2;
#include "ClusterMessageDeclarations.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Transport;
using namespace ClientServerTransport;

GlobalWString ClusterManagerTcpMessage::ProvisionApplicationTypeAction = make_global<std::wstring>(L"ProvisionApplicationTypeAction");
GlobalWString ClusterManagerTcpMessage::CreateApplicationAction = make_global<std::wstring>(L"CreateApplicationAction");
GlobalWString ClusterManagerTcpMessage::UpdateApplicationAction = make_global<std::wstring>(L"UpdateApplicationAction");
GlobalWString ClusterManagerTcpMessage::DeleteApplicationAction = make_global<std::wstring>(L"DeleteApplicationAction");
GlobalWString ClusterManagerTcpMessage::DeleteApplicationAction2 = make_global<std::wstring>(L"DeleteApplicationAction2");
GlobalWString ClusterManagerTcpMessage::UpgradeApplicationAction = make_global<std::wstring>(L"UpgradeApplicationAction");
GlobalWString ClusterManagerTcpMessage::UpdateApplicationUpgradeAction = make_global<std::wstring>(L"UpdateApplicationUpgradeAction");
GlobalWString ClusterManagerTcpMessage::UnprovisionApplicationTypeAction = make_global<std::wstring>(L"UnprovisionApplicationTypeAction");
GlobalWString ClusterManagerTcpMessage::CreateServiceAction = make_global<std::wstring>(L"CreateServiceAction");
GlobalWString ClusterManagerTcpMessage::CreateServiceFromTemplateAction = make_global<std::wstring>(L"CreateServiceFromTemplateAction");
GlobalWString ClusterManagerTcpMessage::DeleteServiceAction = make_global<std::wstring>(L"DeleteServiceAction");
GlobalWString ClusterManagerTcpMessage::GetUpgradeStatusAction = make_global<std::wstring>(L"GetUpgradeStatusAction");
GlobalWString ClusterManagerTcpMessage::ReportUpgradeHealthAction = make_global<std::wstring>(L"ReportUpgradeHealthAction");
GlobalWString ClusterManagerTcpMessage::MoveNextUpgradeDomainAction = make_global<std::wstring>(L"MoveNextUpgradeDomainAction");
GlobalWString ClusterManagerTcpMessage::ProvisionFabricAction = make_global<std::wstring>(L"ProvisionFabricAction");
GlobalWString ClusterManagerTcpMessage::UpgradeFabricAction = make_global<std::wstring>(L"UpgradeFabricAction");
GlobalWString ClusterManagerTcpMessage::UpdateFabricUpgradeAction = make_global<std::wstring>(L"UpdateFabricUpgradeAction");
GlobalWString ClusterManagerTcpMessage::GetFabricUpgradeStatusAction = make_global<std::wstring>(L"GetFabricUpgradeStatusAction");
GlobalWString ClusterManagerTcpMessage::ReportFabricUpgradeHealthAction = make_global<std::wstring>(L"ReportFabricUpgradeHealthAction");
GlobalWString ClusterManagerTcpMessage::MoveNextFabricUpgradeDomainAction = make_global<std::wstring>(L"MoveNextFabricUpgradeDomainAction");
GlobalWString ClusterManagerTcpMessage::UnprovisionFabricAction = make_global<std::wstring>(L"UnprovisionFabricAction");
GlobalWString ClusterManagerTcpMessage::StartInfrastructureTaskAction = make_global<std::wstring>(L"StartInfrastructureTaskAction");
GlobalWString ClusterManagerTcpMessage::FinishInfrastructureTaskAction = make_global<std::wstring>(L"FinishInfrastructureTaskAction");
GlobalWString ClusterManagerTcpMessage::RollbackApplicationUpgradeAction = make_global<std::wstring>(L"RollbackApplicationUpgradeAction");
GlobalWString ClusterManagerTcpMessage::RollbackFabricUpgradeAction = make_global<std::wstring>(L"RollbackFabricUpgradeAction");

GlobalWString ClusterManagerTcpMessage::CreateApplicationResourceAction = make_global<std::wstring>(L"CreateApplicationResourceAction");

const Actor::Enum ClusterManagerTcpMessage::actor_ = Actor::CM;
