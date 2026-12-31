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
using namespace Client;
using namespace ClientServerTransport;

GlobalWString CentralSecretServiceMessage::GetSecretsAction = make_global<std::wstring>(L"GetSecretsAction");
GlobalWString CentralSecretServiceMessage::SetSecretsAction = make_global<std::wstring>(L"SetSecretsAction");
GlobalWString CentralSecretServiceMessage::RemoveSecretsAction = make_global<std::wstring>(L"RemoveSecretsAction");
GlobalWString CentralSecretServiceMessage::GetSecretVersionsAction = make_global<std::wstring>(L"GetSecretVersionsAction");

void WrapForCentralSecretService(ClientServerRequestMessage & requestMessage)
{
    ServiceRoutingAgentMessage::WrapForRoutingAgent(requestMessage, ServiceTypeIdentifier::CentralSecretServiceTypeId);
}

CentralSecretServiceMessage::CentralSecretServiceMessage(
    std::wstring const & action,
    std::unique_ptr<ClientServerMessageBody> && body)
    : ClientServerRequestMessage(action, Actor::CSS, std::move(body))
{
    WrapForCentralSecretService(*this);
}

CentralSecretServiceMessage::CentralSecretServiceMessage(
    std::wstring const & action,
    std::unique_ptr<ClientServerMessageBody> && body,
    Common::ActivityId const & activityId)
    : ClientServerRequestMessage(action, Actor::CSS, std::move(body), activityId)
{
    WrapForCentralSecretService(*this);
}

CentralSecretServiceMessage::CentralSecretServiceMessage(
    std::wstring const & action,
    Common::ActivityId const & activityId)
    : ClientServerRequestMessage(action, Actor::CSS, activityId)
{
    WrapForCentralSecretService(*this);
}

CentralSecretServiceMessage::CentralSecretServiceMessage()
    : ClientServerRequestMessage()
{
    WrapForCentralSecretService(*this);
}

CentralSecretServiceMessageUPtr CentralSecretServiceMessage::CreateRequestMessage(
    std::wstring const & action,
    std::unique_ptr<ServiceModel::ClientServerMessageBody> && body)
{
    return std::make_unique<CentralSecretServiceMessage>(
            action, 
            std::move(body));
}

CentralSecretServiceMessageUPtr CentralSecretServiceMessage::CreateRequestMessage(
    std::wstring const & action,
    std::unique_ptr<ServiceModel::ClientServerMessageBody> && body,
    Common::ActivityId const & activityId)
{
    return std::make_unique<CentralSecretServiceMessage>(
        action,
        std::move(body),
        activityId);
}
