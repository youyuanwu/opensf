// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
import opensf.servicemodel.naming;
import opensf.servicemodel.faultanalysis;
import opensf.servicemodel.chaos;
#include "FaultMessageDeclarations.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Transport;
using namespace ServiceModel;
using namespace SystemServices;
using namespace ClientServerTransport;

GlobalWString FaultAnalysisServiceTcpMessage::StartPartitionDataLossAction = make_global<std::wstring>(L"StartPartitionDataLossAction");
GlobalWString FaultAnalysisServiceTcpMessage::GetPartitionDataLossProgressAction = make_global<std::wstring>(L"GetPartitionDataLossProgressAction");
GlobalWString FaultAnalysisServiceTcpMessage::StartPartitionQuorumLossAction = make_global<std::wstring>(L"StartPartitionQuorumLossAction");
GlobalWString FaultAnalysisServiceTcpMessage::GetPartitionQuorumLossProgressAction = make_global<std::wstring>(L"GetPartitionQuorumLossProgressAction");
GlobalWString FaultAnalysisServiceTcpMessage::StartPartitionRestartAction = make_global<std::wstring>(L"StartPartitionRestartAction");
GlobalWString FaultAnalysisServiceTcpMessage::GetPartitionRestartProgressAction = make_global<std::wstring>(L"GetPartitionRestartProgressAction");
GlobalWString FaultAnalysisServiceTcpMessage::CancelTestCommandAction = make_global<std::wstring>(L"CancelTestCommandAction");
GlobalWString FaultAnalysisServiceTcpMessage::StartChaosAction = make_global<std::wstring>(L"StartChaosAction");
GlobalWString FaultAnalysisServiceTcpMessage::StopChaosAction = make_global<std::wstring>(L"StopChaosAction");
GlobalWString FaultAnalysisServiceTcpMessage::GetChaosAction = make_global<std::wstring>(L"GetChaosAction");
GlobalWString FaultAnalysisServiceTcpMessage::GetChaosReportAction = make_global<std::wstring>(L"GetChaosReportAction");
GlobalWString FaultAnalysisServiceTcpMessage::GetChaosEventsAction = make_global<std::wstring>(L"GetChaosEventsAction");
GlobalWString FaultAnalysisServiceTcpMessage::GetChaosScheduleAction = make_global<std::wstring>(L"GetChaosScheduleAction");
GlobalWString FaultAnalysisServiceTcpMessage::PostChaosScheduleAction = make_global<std::wstring>(L"PostChaosScheduleAction");
GlobalWString FaultAnalysisServiceTcpMessage::StartNodeTransitionAction = make_global<std::wstring>(L"StartNodeTransitionAction");
GlobalWString FaultAnalysisServiceTcpMessage::GetNodeTransitionProgressAction = make_global<std::wstring>(L"GetNodeTransitionProgressAction");

void FaultAnalysisServiceTcpMessage::WrapForFaultAnalysisService()
{
    ServiceRoutingAgentMessage::WrapForRoutingAgent(
        *this,
        ServiceTypeIdentifier(
            ServicePackageIdentifier(
                ApplicationIdentifier::FabricSystemAppId->ToString(),
                SystemServiceApplicationNameHelper::FaultAnalysisServicePackageName),
            SystemServiceApplicationNameHelper::FaultAnalysisServiceType));
}

const Actor::Enum FaultAnalysisServiceTcpMessage::actor_ = Actor::FAS;
