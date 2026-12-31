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

GlobalWString InfrastructureServiceTcpMessage::RunCommandAction = make_global<std::wstring>(L"RunCommandAction");
GlobalWString InfrastructureServiceTcpMessage::InvokeInfrastructureCommandAction = make_global<std::wstring>(L"InvokeInfrastructureCommandAction");
GlobalWString InfrastructureServiceTcpMessage::InvokeInfrastructureQueryAction = make_global<std::wstring>(L"InvokeInfrastructureQueryAction");
GlobalWString InfrastructureServiceTcpMessage::ReportStartTaskSuccessAction = make_global<std::wstring>(L"ReportStartTaskSuccessAction");
GlobalWString InfrastructureServiceTcpMessage::ReportFinishTaskSuccessAction = make_global<std::wstring>(L"ReportFinishTaskSuccessAction");
GlobalWString InfrastructureServiceTcpMessage::ReportTaskFailureAction = make_global<std::wstring>(L"ReportTaskFailureAction");

void InfrastructureServiceTcpMessage::WrapForInfrastructureService()
{
    ServiceRoutingAgentMessage::WrapForRoutingAgent(
        *this,
        ServiceTypeIdentifier(
            ServicePackageIdentifier(
                ApplicationIdentifier::FabricSystemAppId->ToString(),
                SystemServiceApplicationNameHelper::InfrastructureServicePackageName),
            SystemServiceApplicationNameHelper::InfrastructureServiceType));
}

const Actor::Enum InfrastructureServiceTcpMessage::actor_ = Actor::IS;
