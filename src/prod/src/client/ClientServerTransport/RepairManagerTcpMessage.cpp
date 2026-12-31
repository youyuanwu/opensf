// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
import opensf.servicemodel.naming;
#include "ServiceMessageDeclarations.h"
import opensf.node.services;
#include "RepairManagerTcpMessage.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Transport;
using namespace ServiceModel;
using namespace SystemServices;
using namespace ClientServerTransport;

GlobalWString RepairManagerTcpMessage::CreateRepairRequestAction = make_global<std::wstring>(L"CreateRepairRequestAction");
GlobalWString RepairManagerTcpMessage::CancelRepairRequestAction = make_global<std::wstring>(L"CancelRepairRequestAction");
GlobalWString RepairManagerTcpMessage::ForceApproveRepairAction = make_global<std::wstring>(L"ForceApproveRepairAction");
GlobalWString RepairManagerTcpMessage::DeleteRepairRequestAction = make_global<std::wstring>(L"DeleteRepairRequestAction");
GlobalWString RepairManagerTcpMessage::UpdateRepairExecutionStateAction = make_global<std::wstring>(L"UpdateRepairExecutionStateAction");
GlobalWString RepairManagerTcpMessage::OperationSuccessAction = make_global<std::wstring>(L"OperationSuccessAction");
GlobalWString RepairManagerTcpMessage::UpdateRepairTaskHealthPolicyAction = make_global<std::wstring>(L"UpdateRepairTaskHealthPolicyAction");

const Actor::Enum RepairManagerTcpMessage::actor_ = Actor::RM;

void RepairManagerTcpMessage::WrapForRepairManager()
{
    ServiceRoutingAgentMessage::WrapForRoutingAgent(
        *this,
        *ServiceTypeIdentifier::RepairManagerServiceTypeId);
}
