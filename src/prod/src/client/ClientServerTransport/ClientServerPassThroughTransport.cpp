// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
import opensf.servicemodel.naming;
#include "ClientTransportDeclarations.h"
#include "NamingTcpMessageImports.h"
#include "Naming/ClientIdentityHeader.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Transport;
using namespace Client;
using namespace ClientServerTransport;
using namespace ServiceModel;
using namespace Naming;

static const Common::StringLiteral TraceType("ClientServerPassThroughTransport");
const GlobalWString ClientServerPassThroughTransport::FriendlyName = make_global<std::wstring>(L"PassThroughFabricClient");

class ClientServerPassThroughTransport::RequestReplyAsyncOperation
    : public TimedAsyncOperation
{
public:
    RequestReplyAsyncOperation(
        ClientServerPassThroughTransport &owner,
        ClientServerRequestMessageUPtr &&message,
        TimeSpan const &timeout,
        AsyncCallback const &callback,
        AsyncOperationSPtr const &parent)
        : TimedAsyncOperation(timeout, callback, parent)
        , owner_(owner)
        , message_(std::move(message))
    {
    }

    void OnStart(AsyncOperationSPtr const &thisSPtr)
    {
        auto op = owner_.namingMessageProcessorSPtr_->BeginProcessRequest(
            std::move(message_->GetTcpMessage()),
            RemainingTime,
            [this](AsyncOperationSPtr const &operation)
            {
                this->OnRequestReplyComplete(operation, false);
            },
            thisSPtr);

        OnRequestReplyComplete(op, true);
    }

    void OnRequestReplyComplete(AsyncOperationSPtr const &operation, bool expectedCompletedSynchronously)
    {
        if (operation->CompletedSynchronously != expectedCompletedSynchronously)
        {
            return;
        }

        MessageUPtr reply;
        auto error = owner_.namingMessageProcessorSPtr_->EndProcessRequest(operation, reply);
        if (!error.IsSuccess())
        {
            reply = std::move(NamingTcpMessage::GetClientOperationFailureReply(std::move(error))->GetTcpMessage());
        }

        reply_ = std::move(std::make_unique<ClientServerReplyMessage>(std::move(reply)));

        //
        // Response to request is currently dispatched by entreeservice in the same transport thread, so if this thread blocks,
        // it would prevent further responses from the transport queue from being dispatched. So this completion
        // is posted to threadpool.
        //
        auto thisSPtr = operation->Parent;
        Threadpool::Post([thisSPtr]()
        {
            //
            // Send is always successful for passthrough transport
            //
            thisSPtr->TryComplete(thisSPtr, ErrorCodeValue::Success);
        });
    }

    static ErrorCode End(AsyncOperationSPtr const & operation, /* [out] */ ClientServerReplyMessageUPtr & reply)
    {
        auto casted = AsyncOperation::End<RequestReplyAsyncOperation>(operation);
        reply = std::move(casted->reply_);

        return casted->Error;
    }

private:
    ClientServerPassThroughTransport &owner_;
    ClientServerRequestMessageUPtr message_;
    ClientServerReplyMessageUPtr reply_;
};

class ClientServerPassThroughTransport::ProcessNotificationAsyncOperation
    : public TimedAsyncOperation
{
public:
    ProcessNotificationAsyncOperation(
        ClientServerPassThroughTransport &owner,
        Transport::MessageUPtr &&message,
        TimeSpan const &timeout,
        AsyncCallback const &callback,
        AsyncOperationSPtr const &parent)
        : TimedAsyncOperation(timeout, callback, parent)
        , owner_(owner)
        , message_(std::move(message))
    {
    }

    void OnStart(AsyncOperationSPtr const &thisSPtr)
    {
        TimedAsyncOperation::OnStart(thisSPtr);

        //
        // If there is no handler registered, the operation times out.
        //
        owner_.InvokeHandler(thisSPtr, std::move(message_));
    }

    static ErrorCode End(AsyncOperationSPtr const &operation, /* [out] */ ClientServerReplyMessageUPtr & reply)
    {
        auto casted = AsyncOperation::End<ProcessNotificationAsyncOperation>(operation);
        if (casted->Error.IsSuccess())
        {
            reply = std::move(casted->reply_);
        }

        return casted->Error;
    }

    void SetReply(MessageUPtr &&reply) { reply_ = std::move(std::make_unique<ClientServerReplyMessage>(std::move(reply))); }

private:
    ClientServerPassThroughTransport &owner_;
    Transport::MessageUPtr message_;
    ClientServerReplyMessageUPtr reply_;
};


ClientServerPassThroughTransport::ClientServerPassThroughTransport(
    Common::ComponentRoot const &root,
    std::wstring const &traceContext,
    std::wstring const &owner,
    Naming::INamingMessageProcessorSPtr const &namingMessageProcessorSPtr)
    : ClientServerTransport(root)
    , traceContext_(traceContext)
    , notificationHandlerLock_()
    , notificationHandler_(nullptr)
    , namingMessageProcessorSPtr_(namingMessageProcessorSPtr)
{
    //
    // Passthrough send target doesnt have a target address.
    //
    sendTarget_ = std::make_shared<PassThroughSendTarget>(L"", owner, *this);
    
    WriteInfo(
        TraceType,
        traceContext_,
        "Created for Owner:{0} on Node:{1}",
        owner,
        namingMessageProcessorSPtr->Id);
}

ErrorCode ClientServerPassThroughTransport::OnOpen()
{
    return ErrorCodeValue::Success;
}

ErrorCode ClientServerPassThroughTransport::OnClose()
{
    return ErrorCodeValue::Success;
}

void ClientServerPassThroughTransport::OnAbort()
{
}

void ClientServerPassThroughTransport::SetConnectionFaultHandler(IDatagramTransport::ConnectionFaultHandler const &)
{
    //
    // There is no connection fault in this transport. Since the notification handling mechanism in the 
    // gateway currently relies on a connection fault to cleanup the registered notifications, notifications 
    // registered via the passthrough clients would remain, incase the passthrough client goes away. It is
    // ok currently, since the passthrough client's lifetime is tied to the fabricnode.
    //
    return;
}

void ClientServerPassThroughTransport::RemoveConnectionFaultHandler()
{
    return;
}

ErrorCode ClientServerPassThroughTransport::SetSecurity(SecuritySettings const &)
{
    //
    // Since send and receive are just direct function calls, no need for security.
    //
    return ErrorCodeValue::Success;
}

ErrorCode ClientServerPassThroughTransport::SetKeepAliveTimeout(TimeSpan const &)
{
    return ErrorCodeValue::Success;
}

ISendTarget::SPtr ClientServerPassThroughTransport::ResolveTarget(
    std::wstring const &,
    std::wstring const &,
    std::uint64_t )
{
    return sendTarget_;
}

ISendTarget::SPtr ClientServerPassThroughTransport::ResolveTarget(
    std::wstring const &,
    std::wstring const &,
    std::wstring const &)
{
    return sendTarget_;
}

void ClientServerPassThroughTransport::RegisterMessageHandler(
    Actor::Enum ,
    Demuxer::MessageHandler const &,
    bool)
{
    //
    // This transport only supports the actor NamingGateway. The only other actor we register from
    // fabricclient is for the FileTransferGateway. That functionality isnt needed for fabricclients
    // running within fabric.exe. So this is a no-op.
    //
    return;
}

void ClientServerPassThroughTransport::UnregisterMessageHandler(Actor::Enum)
{
    return;
}

void ClientServerPassThroughTransport::SetNotificationHandler(DuplexRequestReply::NotificationHandler const & handler, bool)
{
    AcquireWriteLock writeLock(notificationHandlerLock_);
    notificationHandler_ = handler;
}

void ClientServerPassThroughTransport::RemoveNotificationHandler()
{
    AcquireWriteLock writeLock(notificationHandlerLock_);
    notificationHandler_ = nullptr;
}

AsyncOperationSPtr ClientServerPassThroughTransport::BeginRequestReply(
    ClientServerRequestMessageUPtr && request,
    ISendTarget::SPtr const &to,
    TransportPriority::Enum priority,
    TimeSpan timeout,
    AsyncCallback const &callback,
    AsyncOperationSPtr const &parent)
{
    static_cast<void>(to);
    static_cast<void>(priority);

    request->Headers.Replace(ClientIdentityHeader(L"", *FriendlyName));
    return AsyncOperation::CreateAndStart<RequestReplyAsyncOperation>(
        *this,
        std::move(request),
        timeout,
        callback,
        parent);
}

ErrorCode ClientServerPassThroughTransport::EndRequestReply(
    AsyncOperationSPtr const & operation,
    ClientServerReplyMessageUPtr & reply)
{
    return RequestReplyAsyncOperation::End(operation, reply);
}

ErrorCode ClientServerPassThroughTransport::SendOneWay(
    ISendTarget::SPtr const & target,
    ClientServerRequestMessageUPtr && message,
    Common::TimeSpan expiration,
    Transport::TransportPriority::Enum priority)
{
    static_cast<void>(target);
    static_cast<void>(priority);

    message->Headers.Replace(ClientIdentityHeader(L"", *FriendlyName));
    // TODO: Expiration could be maxvalue, sanitize it.
    namingMessageProcessorSPtr_->BeginProcessRequest(
        std::move(message->GetTcpMessage()),
        expiration,
        [this](AsyncOperationSPtr const &op)
        {
            MessageUPtr message;
            this->namingMessageProcessorSPtr_->EndProcessRequest(op, message);
        },
        Root.CreateAsyncOperationRoot());
    
    //
    // Send is always successful for passthrough transport
    //
    return ErrorCodeValue::Success;
}

AsyncOperationSPtr ClientServerPassThroughTransport::BeginReceiveNotification(
    MessageUPtr && message,
    TimeSpan timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<ProcessNotificationAsyncOperation>(
        *this,
        std::move(message),
        timeout,
        callback,
        parent);
}
    
ErrorCode ClientServerPassThroughTransport::EndReceiveNotification(
    AsyncOperationSPtr const & operation,
    ClientServerReplyMessageUPtr & reply)
{
    return ProcessNotificationAsyncOperation::End(operation, reply);
}

void ClientServerPassThroughTransport::InvokeHandler(
    AsyncOperationSPtr const & operation,
    MessageUPtr && message)
{
    ReceiverContextUPtr receiverContext = std::make_unique<PassThroughReceiverContext>(
        operation,
        message->MessageId,
        sendTarget_,
        *this);

    DuplexRequestReply::NotificationHandler handler = nullptr;
    {
        AcquireReadLock readLock(notificationHandlerLock_);
        handler = notificationHandler_;
    }

    if (handler)
    {
        handler(*message, receiverContext);
    }
    else
    {
        WriteWarning(
            TraceType,
            traceContext_,
            "Notification message Action:{0} being sent when no handler's are registered on the client",
            message->Action);
        
        Assert::TestAssert(
            "Notification message Action:{0} being sent when no handler's are registered on the client",
            message->Action);
    }
}

void ClientServerPassThroughTransport::FinishNotification(
    AsyncOperationSPtr const & operation,
    MessageUPtr & message)
{
    auto notificationOperation = AsyncOperation::Get<ProcessNotificationAsyncOperation>(operation);
    notificationOperation->SetReply(std::move(message));
    operation->TryComplete(operation, ErrorCodeValue::Success);
}
