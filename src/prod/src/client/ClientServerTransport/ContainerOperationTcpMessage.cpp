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

// Keep the string as old name for backward compatibility
GlobalWString ContainerOperationTcpMessage::CreateComposeDeploymentAction = make_global<std::wstring>(L"CreateDockerComposeApplicationAction");
GlobalWString ContainerOperationTcpMessage::DeleteComposeDeploymentAction = make_global<std::wstring>(L"DeleteDockerComposeApplicationAction");
GlobalWString ContainerOperationTcpMessage::UpgradeComposeDeploymentAction = make_global<std::wstring>(L"UpgradeComposeDeploymentAction");
GlobalWString ContainerOperationTcpMessage::RollbackComposeDeploymentUpgradeAction = make_global<std::wstring>(L"RollbackComposeDeploymentUpgradeAction");
GlobalWString ContainerOperationTcpMessage::DeleteSingleInstanceDeploymentAction = make_global<std::wstring>(L"DeleteSingleInstanceDeploymentAction");

const Actor::Enum ContainerOperationTcpMessage::actor_ = Actor::CM;
