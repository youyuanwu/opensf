// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "NamingTcpMessageImports.h"
import opensf.servicemodel.upgrades;
#include "ClusterMessageDeclarations.h"
import opensf.servicemodel.management;
#include "SystemMessageDeclarations.h"
import opensf.servicemodel.faultanalysis;
import opensf.servicemodel.chaos;
#include "FaultMessageDeclarations.h"
import opensf.servicemodel.health;
#include "HealthMessageDeclarations.h"
import opensf.servicemodel.storage;
#include "FileStoreMessageDeclarations.h"
#include "GatewayActions.h"

import std;
import opensf.common.tracing;

namespace ClientServerTransport::GatewayActions
{
#define GATEWAY_ACTION(Message, Operation) \
    Common::GlobalWString const & Message::Operation##Action = ClientServerTransport::Message::Operation##Action;
#include "GatewayActions.inc"
#undef GATEWAY_ACTION
}

using namespace Common;
using namespace Transport;
using namespace ClientServerTransport;

GlobalWString NamingTcpMessage::PingRequestAction = make_global<std::wstring>(L"PingRequest");
GlobalWString NamingTcpMessage::PingReplyAction = make_global<std::wstring>(L"PingReply");
GlobalWString NamingTcpMessage::DeactivateNodeAction = make_global<std::wstring>(L"DeactivateNodeRequest");
GlobalWString NamingTcpMessage::ActivateNodeAction = make_global<std::wstring>(L"ActivateNodeRequest");
GlobalWString NamingTcpMessage::NodeStateRemovedAction = make_global<std::wstring>(L"NodeStateRemovedRequest");
GlobalWString NamingTcpMessage::DeactivateNodesBatchRequestAction = make_global<std::wstring>(L"DeactivateNodesBatchRequest");
GlobalWString NamingTcpMessage::RemoveNodeDeactivationsRequestAction = make_global<std::wstring>(L"RemoveNodeDeactivationsRequest");
GlobalWString NamingTcpMessage::GetNodeDeactivationStatusRequestAction = make_global<std::wstring>(L"GetNodeDeactivationStatusRequest");
GlobalWString NamingTcpMessage::RecoverPartitionsAction = make_global<std::wstring>(L"RecoverPartitionsRequest");
GlobalWString NamingTcpMessage::RecoverPartitionAction = make_global<std::wstring>(L"RecoverPartitionRequest");
GlobalWString NamingTcpMessage::RecoverServicePartitionsAction = make_global<std::wstring>(L"RecoverServicePartitionsRequest");
GlobalWString NamingTcpMessage::RecoverSystemPartitionsAction = make_global<std::wstring>(L"RecoverSystemPartitionsRequest");
GlobalWString NamingTcpMessage::ReportFaultAction = make_global<std::wstring>(L"ReportFaultRequest");
GlobalWString NamingTcpMessage::CreateServiceAction = make_global<std::wstring>(L"CreateServiceRequest");
GlobalWString NamingTcpMessage::UpdateServiceAction = make_global<std::wstring>(L"UpdateServiceRequest");
GlobalWString NamingTcpMessage::DeleteServiceAction = make_global<std::wstring>(L"DeleteServiceRequest");
GlobalWString NamingTcpMessage::GetServiceDescriptionAction = make_global<std::wstring>(L"GetServiceDescriptionRequest");
GlobalWString NamingTcpMessage::CreateNameAction = make_global<std::wstring>(L"CreateNameRequest");
GlobalWString NamingTcpMessage::DeleteNameAction = make_global<std::wstring>(L"DeleteNameRequest");
GlobalWString NamingTcpMessage::NameExistsAction = make_global<std::wstring>(L"NameExistsRequest");
GlobalWString NamingTcpMessage::EnumerateSubNamesAction = make_global<std::wstring>(L"EnumerateSubNamesRequest");
GlobalWString NamingTcpMessage::EnumeratePropertiesAction = make_global<std::wstring>(L"EnumeratePropertiesRequest");
GlobalWString NamingTcpMessage::ResolveNameOwnerAction = make_global<std::wstring>(L"ResolveNameOwnerRequest");
GlobalWString NamingTcpMessage::PropertyBatchAction = make_global<std::wstring>(L"PropertyBatchRequest");
GlobalWString NamingTcpMessage::ResolveServiceAction = make_global<std::wstring>(L"ResolveServiceRequest");
GlobalWString NamingTcpMessage::ResolveSystemServiceAction = make_global<std::wstring>(L"ResolveSystemServiceRequest");
GlobalWString NamingTcpMessage::PrefixResolveServiceAction = make_global<std::wstring>(L"PrefixResolveServiceRequest");
GlobalWString NamingTcpMessage::ResolvePartitionAction = make_global<std::wstring>(L"ResolvePartitionRequest");
GlobalWString NamingTcpMessage::ServiceLocationChangeListenerAction = make_global<std::wstring>(L"ServiceLocationChangeListener");
GlobalWString NamingTcpMessage::StartNodeAction = make_global<std::wstring>(L"StartNodeRequest");
GlobalWString NamingTcpMessage::SetAclAction = make_global<std::wstring>(L"SetAcl");
GlobalWString NamingTcpMessage::GetAclAction = make_global<std::wstring>(L"GetAcl");
GlobalWString NamingTcpMessage::RegisterServiceNotificationFilterRequestAction = make_global<std::wstring>(L"RegisterServiceNotificationFilterRequest");
GlobalWString NamingTcpMessage::RegisterServiceNotificationFilterReplyAction = make_global<std::wstring>(L"RegisterServiceNotificationFilterReply");
GlobalWString NamingTcpMessage::UnregisterServiceNotificationFilterRequestAction = make_global<std::wstring>(L"UnregisterServiceNotificationFilterRequest");
GlobalWString NamingTcpMessage::UnregisterServiceNotificationFilterReplyAction = make_global<std::wstring>(L"UnregisterServiceNotificationFilterReply");
GlobalWString NamingTcpMessage::ServiceNotificationRequestAction = make_global<std::wstring>(L"ServiceNotificationRequest");
GlobalWString NamingTcpMessage::ServiceNotificationReplyAction = make_global<std::wstring>(L"ServiceNotificationReply");
GlobalWString NamingTcpMessage::NotificationClientConnectionRequestAction = make_global<std::wstring>(L"NotificationClientConnectionRequest");
GlobalWString NamingTcpMessage::NotificationClientConnectionReplyAction = make_global<std::wstring>(L"NotificationClientConnectionReply");
GlobalWString NamingTcpMessage::NotificationClientSynchronizationRequestAction = make_global<std::wstring>(L"NotificationClientSynchronizationRequest");
GlobalWString NamingTcpMessage::NotificationClientSynchronizationReplyAction = make_global<std::wstring>(L"NotificationClientSynchronizationReply");
GlobalWString NamingTcpMessage::CreateSystemServiceRequestAction = make_global<std::wstring>(L"CreateSystemServiceRequest");
GlobalWString NamingTcpMessage::DeleteSystemServiceRequestAction = make_global<std::wstring>(L"DeleteSystemServiceRequest");
GlobalWString NamingTcpMessage::DeleteSystemServiceReplyAction = make_global<std::wstring>(L"DeleteSystemServiceReply");
GlobalWString NamingTcpMessage::ResolveSystemServiceRequestAction = make_global<std::wstring>(L"ResolveSystemServiceRequest");
GlobalWString NamingTcpMessage::ResolveSystemServiceReplyAction = make_global<std::wstring>(L"ResolveSystemServiceReply");
GlobalWString NamingTcpMessage::ResetPartitionLoadAction = make_global<std::wstring>(L"ResetPartitionLoad");
GlobalWString NamingTcpMessage::ToggleVerboseServicePlacementHealthReportingAction = make_global<std::wstring>(L"ToggleVerboseServicePlacementHealthReporting");
GlobalWString NamingTcpMessage::CreateNetworkAction = make_global<std::wstring>(L"CreateNetwork");
GlobalWString NamingTcpMessage::DeleteNetworkAction = make_global<std::wstring>(L"DeleteNetwork");

GlobalWString NamingTcpMessage::ClientOperationFailureAction = make_global<std::wstring>(L"ClientOperationFailure");

// - these definition needs to be removed after abstracting tcp transport from client
GlobalWString NamingTcpMessage::DeleteServiceReplyAction = make_global<std::wstring>(L"DeleteServiceReply");

const Transport::Actor::Enum NamingTcpMessage::actor_ = Actor::NamingGateway;
