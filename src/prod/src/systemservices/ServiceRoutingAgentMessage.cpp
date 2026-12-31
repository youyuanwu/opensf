// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceMessageTypes.h"
#include "client/ClientServerTransport/QueryAddressHeader.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Transport;
using namespace SystemServices;

StringLiteral const TraceComponent("ServiceRoutingAgentMessage");

GlobalWString ServiceRoutingAgentMessage::IpcFailureAction = make_global<std::wstring>(L"IpcFailureAction");

GlobalWString ServiceRoutingAgentMessage::ServiceRouteRequestAction = make_global<std::wstring>(L"ServiceRouteRequest");

GlobalWString ServiceRoutingAgentMessage::ForwardMessageAction = make_global<std::wstring>(L"ForwardMessage");

GlobalWString ServiceRoutingAgentMessage::ForwardToFileStoreMessageAction = make_global<std::wstring>(L"ForwardToFileStoreMessage");

GlobalWString ServiceRoutingAgentMessage::ForwardToTvsMessageAction = make_global<std::wstring>(L"ForwardToTvsMessage");

void ServiceRoutingAgentMessage::WrapForIpc(/* [in][out] */ Message & message)
{
    WrapForIpc(message, message.Actor, message.Action);
}

void ServiceRoutingAgentMessage::WrapForIpc(/* [in][out] */ Message & message, Actor::Enum const actor, std::wstring const & action)
{
    message.Headers.Replace(ServiceRoutingAgentProxyHeader(actor, action));
    SetRoutingAgentHeaders(message, ServiceRouteRequestAction);
}

ErrorCode ServiceRoutingAgentMessage::UnwrapFromIpc(/* [in][out] */ Message & message)
{
    ServiceRoutingAgentProxyHeader proxyHeader;
    if (!message.Headers.TryReadFirst(proxyHeader))
    {
        Assert::TestAssert("ServiceRoutingAgentProxyHeader missing: {0}", message.MessageId);

        return ErrorCodeValue::InvalidMessage;
    }

    FabricActivityHeader activityHeader;
    if (!message.Headers.TryReadFirst(activityHeader))
    {
        activityHeader = FabricActivityHeader(Guid::NewGuid());

        Assert::TestAssert("FabricActivityHeader missing, generated activity {0}: {1}", activityHeader, message.MessageId);
    }

    ForwardMessageHeader forwardHeader;
    bool hasForwardHeader = message.Headers.TryReadFirst(forwardHeader);

    TimeoutHeader timeoutHeader;
    bool hasTimeoutHeader = message.Headers.TryReadFirst(timeoutHeader);

    MessageIdHeader messageIdHeader;
    bool hasMessageIdHeader = message.Headers.TryReadFirst(messageIdHeader);

    Query::QueryAddressHeader queryAddressHeader;
    bool hasQueryAddressHeader = message.Headers.TryReadFirst(queryAddressHeader);

    RequestInstanceHeader requestInstanceHeader;
    bool hasRequestInstanceHeader = message.Headers.TryReadFirst(requestInstanceHeader);

    message.Headers.RemoveAll();

    message.Headers.Replace(ActorHeader(proxyHeader.Actor));
    message.Headers.Replace(ActionHeader(proxyHeader.Action));
    message.Headers.Replace(activityHeader);

    if (hasForwardHeader) { message.Headers.Replace(forwardHeader); }
    if (hasTimeoutHeader) { message.Headers.Replace(timeoutHeader); }
    if (hasMessageIdHeader) { message.Headers.Replace(messageIdHeader); }
    if (hasQueryAddressHeader) { message.Headers.Replace(queryAddressHeader); }
    if (hasRequestInstanceHeader) { message.Headers.Replace(requestInstanceHeader); }

    return ErrorCodeValue::Success;
}

void ServiceRoutingAgentMessage::WrapForRoutingAgent(/* [in][out] */ Message & message, ServiceModel::ServiceTypeIdentifier const & typeId)
{
    message.Headers.Replace(ServiceRoutingAgentHeader(message.Actor, message.Action, typeId));

    SetRoutingAgentHeaders(message, ServiceRouteRequestAction);
}

void ServiceRoutingAgentMessage::WrapForRoutingAgent(/* [in][out] */ Client::ClientServerRequestMessage & message, ServiceModel::ServiceTypeIdentifier const & typeId)
{
    message.Headers.Replace(ServiceRoutingAgentHeader(message.Actor, message.Action, typeId));

    SetRoutingAgentHeaders(message, ServiceRouteRequestAction);
}

ErrorCode ServiceRoutingAgentMessage::RewrapForRoutingAgentProxy(/* [in][out] */ Message & message, ServiceRoutingAgentHeader const & routingAgentHeader)
{
    SystemServiceFilterHeader filterHeader;
    if (!message.Headers.TryReadFirst(filterHeader))
    {
        TRACE_LEVEL_AND_TESTASSERT(Trace.WriteWarning, TraceComponent, "SystemServiceFilterHeader missing {0}", message.MessageId)

            return ErrorCodeValue::InvalidMessage;
    }

    FabricActivityHeader activityHeader;
    if (!message.Headers.TryReadFirst(activityHeader))
    {
        activityHeader = FabricActivityHeader(Guid::NewGuid());

        TRACE_LEVEL_AND_TESTASSERT(Trace.WriteInfo, TraceComponent, "SystemServiceFilterHeader missing {0}", message.MessageId)
    }

    TimeoutHeader timeoutHeader;
    bool hasTimeoutHeader = message.Headers.TryReadFirst(timeoutHeader);

    MessageIdHeader messageIdHeader;
    bool hasMessageIdHeader = message.Headers.TryReadFirst(messageIdHeader);

    Query::QueryAddressHeader queryAddressHeader;
    bool hasQueryAddressHeader = message.Headers.TryReadFirst(queryAddressHeader);

    RequestInstanceHeader requestInstanceHeader;
    bool hasRequestInstanceHeader = message.Headers.TryReadFirst(requestInstanceHeader);

    message.Headers.RemoveAll();

    message.Headers.Replace(filterHeader);
    message.Headers.Replace(activityHeader);

    if (hasTimeoutHeader) { message.Headers.Replace(timeoutHeader); }
    if (hasMessageIdHeader) { message.Headers.Replace(messageIdHeader); }
    if (hasQueryAddressHeader) { message.Headers.Replace(queryAddressHeader); }
    if (hasRequestInstanceHeader) { message.Headers.Replace(requestInstanceHeader); }

    WrapForIpc(message, routingAgentHeader.Actor, routingAgentHeader.Action);

    return ErrorCodeValue::Success;
}

void ServiceRoutingAgentMessage::WrapForForwarding(/* [in][out] */ Transport::Message & message)
{
    message.Headers.Replace(ForwardMessageHeader(message.Actor, message.Action));
    message.Headers.Replace(ActorHeader(Actor::NamingGateway));
    message.Headers.Replace(ActionHeader(ForwardMessageAction));
}

void ServiceRoutingAgentMessage::WrapForForwardingToFileStoreService(/* [in][out] */ Transport::Message & message)
{
    message.Headers.Replace(ForwardMessageHeader(message.Actor, message.Action));
    message.Headers.Replace(ActorHeader(Actor::NamingGateway));
    message.Headers.Replace(ActionHeader(ForwardToFileStoreMessageAction));
}

void ServiceRoutingAgentMessage::WrapForForwardingToTokenValidationService(/* [in][out] */ Transport::Message & message)
{
    message.Headers.Replace(ForwardMessageHeader(message.Actor, message.Action));
    message.Headers.Replace(ActorHeader(Actor::NamingGateway));
    message.Headers.Replace(ActionHeader(ForwardToTvsMessageAction));
}

void ServiceRoutingAgentMessage::WrapForForwarding(/* [in][out] */ Client::ClientServerRequestMessage & message)
{
    message.Headers.Replace(ForwardMessageHeader(message.Actor, message.Action));
    message.Headers.Replace(ActorHeader(Actor::NamingGateway));
    message.Headers.Replace(ActionHeader(ForwardMessageAction));
}

void ServiceRoutingAgentMessage::WrapForForwardingToFileStoreService(/* [in][out] */ Client::ClientServerRequestMessage & message)
{
    message.Headers.Replace(ForwardMessageHeader(message.Actor, message.Action));
    message.Headers.Replace(ActorHeader(Actor::NamingGateway));
    message.Headers.Replace(ActionHeader(ForwardToFileStoreMessageAction));
}

void ServiceRoutingAgentMessage::WrapForForwardingToTokenValidationService(/* [in][out] */ Client::ClientServerRequestMessage & message)
{
    message.Headers.Replace(ForwardMessageHeader(message.Actor, message.Action));
    message.Headers.Replace(ActorHeader(Actor::NamingGateway));
    message.Headers.Replace(ActionHeader(ForwardToTvsMessageAction));
}

ErrorCode ServiceRoutingAgentMessage::ValidateIpcReply(/* [in] */ Message & reply)
{
    if (reply.Action == IpcFailureAction)
    {
        IpcFailureBody body;
        if (reply.GetBody(body))
        {
            return body.TakeError();
        }
        else
        {
            return ErrorCodeValue::OperationFailed;
        }
    }
    else
    {
        return ErrorCodeValue::Success;
    }
}

MessageUPtr ServiceRoutingAgentMessage::CreateMessage(std::wstring const & action)
{
    MessageUPtr message(std::make_unique<Message>());

    SetRoutingAgentHeaders(*message, action);

    return message;
}

void ServiceRoutingAgentMessage::SetRoutingAgentHeaders(/* [in][out] */ Message & message, std::wstring const & action)
{
    message.Headers.Replace(ActorHeader(Actor::ServiceRoutingAgent));
    message.Headers.Replace(ActionHeader(action));
}

void ServiceRoutingAgentMessage::SetRoutingAgentHeaders(/* [in][out] */ Client::ClientServerRequestMessage & message, std::wstring const & action)
{
    message.Headers.Replace(ActorHeader(Actor::ServiceRoutingAgent));
    message.Headers.Replace(ActionHeader(action));
}

void ServiceRoutingAgentMessage::SetForwardingHeaders(
    /* [in][out] */ Message & message,
    Actor::Enum const actor,
    std::wstring const & action,
    ServiceModel::ServiceTypeIdentifier const & typeId)
{
    message.Headers.Replace(ServiceRoutingAgentHeader(actor, action, typeId));
    message.Headers.Replace(ForwardMessageHeader(Actor::ServiceRoutingAgent, ServiceRouteRequestAction));
}
