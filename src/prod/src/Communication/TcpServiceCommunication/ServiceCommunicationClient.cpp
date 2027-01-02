// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "ServiceCommunicationClient.h"
#include "ServiceCommunicationClient.DisconnectAsyncOperation.h"
#include "ServiceCommunicationClient.SendRequestAsyncOperation.h"
#include "ServiceCommunicationClient.TryConnectAsyncOperation.h"
#include "ServiceCommunicationTransportSettings.h"
#include "Transport/DatagramTransportFactory.h"
#include "Transport/Demuxer.h"
#include "Transport/FabricActivityHeader.h"
#include "api/definitions/IServiceCommunicationMessageHandler.h"
#include "api/definitions/IServiceConnectionEventHandler.h"

import std;
import opensf.common.tracing;
import opensf.communication.tcp.protocol;

using namespace Common;
using namespace Communication::TcpServiceCommunication;
using namespace Transport;
using namespace Api;

static const StringLiteral TraceType("ServiceCommunicationClient");

class ServiceCommunicationClient::ProcessRequestAsyncOperation
    : public TimedAsyncOperation
{
    DENY_COPY(ProcessRequestAsyncOperation);

public:
    ProcessRequestAsyncOperation(
        /* [in] */ IServiceCommunicationMessageHandlerPtr const & service,
        std::wstring const & clientId,
        MessageUPtr && message,
        ReceiverContextUPtr && receiverContext,
        TimeSpan const & timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
        : TimedAsyncOperation(timeout, callback, parent)
        , messageHandler_(service)
        , request_(std::move(message))
        , receiverContext_(std::move(receiverContext))
        , clientId_(clientId)
    {
    }

    virtual ~ProcessRequestAsyncOperation() {}

    __declspec(property(get = get_MessageHandler)) IServiceCommunicationMessageHandlerPtr & MessageHandler;
    IServiceCommunicationMessageHandlerPtr & get_MessageHandler() { return messageHandler_; }

    __declspec(property(get = get_Request)) Message & Request;
    Message & get_Request() { return *request_; }

    static ErrorCode End(AsyncOperationSPtr const & operation, /* [out] */ MessageUPtr & reply, /* [out] */ ReceiverContextUPtr & receiverContext)
    {
        auto casted = AsyncOperation::End<ProcessRequestAsyncOperation>(operation);
        if (casted->Error.IsSuccess())
        {
            reply = std::move(casted->reply_);
        }
        receiverContext = std::move(casted->receiverContext_);

        return casted->Error;
    }

protected:

    void OnStart(AsyncOperationSPtr const & thisSPtr)
    {
        if (Protocol::IsAsyncOperation(request_->Headers))
        {
            auto operation = this->MessageHandler->BeginProcessRequest(
                clientId_,
                std::move(request_),
                this->RemainingTime,
                [this](AsyncOperationSPtr const & operation) { this->OnProcessRequestComplete(operation, false); },
                thisSPtr);

            this->OnProcessRequestComplete(operation, true);
        }
        else
        {
            auto error = this->MessageHandler->HandleOneWay(
                clientId_,
                std::move(request_));

            this->TryComplete(thisSPtr, error);
        }
    }

private:

    void OnProcessRequestComplete(AsyncOperationSPtr const & operation, bool expectedCompletedSynchronously)
    {
        if (operation->CompletedSynchronously != expectedCompletedSynchronously)
        {
            return;
        }

        ErrorCode error = this->MessageHandler->EndProcessRequest(operation, reply_);
        this->TryComplete(operation->Parent, error);
    }

    IServiceCommunicationMessageHandlerPtr  messageHandler_;
    MessageUPtr request_;
    std::wstring clientId_;
    ReceiverContextUPtr receiverContext_;
    MessageUPtr reply_;
};

ServiceCommunicationClient::ServiceCommunicationClient(ServiceCommunicationTransportSettingsUPtr  const & settings,
                                                       std::wstring const & serverAddress,
                                                       IServiceCommunicationMessageHandlerPtr const &  messageHandler,
                                                       IServiceConnectionEventHandlerPtr const & eventHandler,
                                                        bool explicitConnect)
                                                       : StateMachine(Created)
                                                       , connectError_()
                                                       ,clientId_(Guid::NewGuid().ToString())
                                                       ,transport_(DatagramTransportFactory::CreateTcpClient(clientId_, L"ServiceCommunicationClient"))
                                                       , demuxer_(std::make_unique<Demuxer>(*this, transport_))
                                                       , requestReply_(*this, transport_, false /* dispatchOnTransportThread */)
                                                       , serverAddress_(serverAddress)
                                                       , eventHandler_(eventHandler)
                                                       , messageHandler_(messageHandler)
                                                       , securitySettings_(settings->get_SecuritySetting())
                                                       , useSscTls_(settings->UseSscTls())
                                                       , explicitConnect_(explicitConnect)
{
    transport_->SetMaxOutgoingFrameSize(settings->MaxMessageSize);
    transport_->EnableInboundActivityTracing();
    transport_->SetKeepAliveTimeout(settings->KeepAliveTimeout);
    transport_->SetConnectionIdleTimeout(TimeSpan::Zero);
    demuxer_->SetReplyHandler(this->requestReply_);
    requestReply_.EnableDifferentTimeoutError();
    this->connectTimeout_ = settings->ConnectTimeout;
}

ErrorCode ServiceCommunicationClient::Release()
{
    transport_->RemoveConnectionFaultHandler();
    this->transport_->Stop();
    this->requestReply_.Close();
    return this->demuxer_->Close();
}

ErrorCode ServiceCommunicationClient::OnClose()
{
    return Release();;
}

void ServiceCommunicationClient::OnAbort()
{
    Release();
}

void ServiceCommunicationClient::AbortClient()
{
    this->Abort();
}

void ServiceCommunicationClient::CloseClient()
{
    auto error = this->TransitionToClosed();
    if (error.IsSuccess())
    {
        OnClose();
    }
}

ServiceCommunicationClient::~ServiceCommunicationClient()
{
    OnClose();
}

ErrorCode ServiceCommunicationClient::Open()
{
    auto error = this->TransitionToOpening();
    if(error.IsSuccess())
    {
        error =  OnOpen();
       if(error.IsSuccess())
       {
           error = this->TransitionToOpened();
       }
    }
    return error;
}

ErrorCode ServiceCommunicationClient::OnOpen()
{
    requestReply_.Open();

    std::wstring transportAddress;
    auto errorCode = this->SetServiceLocation(transportAddress);
    if (!errorCode.IsSuccess())
    {
        return errorCode;
    }

    errorCode = useSscTls_ ? transport_->SetSscSecurity(securitySettings_) : transport_->SetSecurity(securitySettings_);

    if (!errorCode.IsSuccess())
    {
        return errorCode;
    }

    this->demuxer_->RegisterMessageHandler(
        Actor::ServiceCommunicationActor,
        [this](MessageUPtr & message, ReceiverContextUPtr & context)
    {
        this->ProcessRequest(this->messageHandler_, message, context);

    }, true);

    errorCode = this->demuxer_->Open();
    if (!errorCode.IsSuccess())
    {
        return errorCode;
    }

    auto root = this->CreateComponentRoot();

    transport_->SetConnectionFaultHandler([this, root](ISendTarget const & target, ErrorCode const & error)
    {
        WriteNoise(TraceType,this->clientId_, "Disconnecting connection for the SendTarget : {0} with the ErroCode : {1}", target.TraceId(), error);
        this->OnDisconnect(error);
    });

    errorCode = this->transport_->Start();

    if (errorCode.IsSuccess())
    {
        serverSendTarget_ = transport_->ResolveTarget(transportAddress);
    }

    if (explicitConnect_)
    {
        //It needs to be called after we set set service location
        this->commonMessageHeadersSptr_ = this->CreateSharedHeaders();
    }
    
    return errorCode;
}

AsyncOperationSPtr ServiceCommunicationClient::BeginOpen(
    Common::TimeSpan const & timeout,
    Common::AsyncCallback const & callback,
    Common::AsyncOperationSPtr const & parent) 
{
    return AsyncOperation::CreateAndStart<TryConnectAsyncOperation>(
        *this,
        timeout,
        callback,
        parent);
}

ErrorCode ServiceCommunicationClient::EndOpen(Common::AsyncOperationSPtr const &  operation)
{
    return TryConnectAsyncOperation::End(operation);
}

AsyncOperationSPtr ServiceCommunicationClient::BeginClose(
    Common::TimeSpan const & timeout,
    Common::AsyncCallback const &  callback,
    Common::AsyncOperationSPtr const & parent) 
{
    return AsyncOperation::CreateAndStart<DisconnectAsyncOperation>(
        *this,
        timeout,
        callback,
        parent);
}

ErrorCode ServiceCommunicationClient::EndClose(
    Common::AsyncOperationSPtr const & operation
)
{
    return DisconnectAsyncOperation::End(operation);
}

AsyncOperationSPtr ServiceCommunicationClient::BeginRequest(
    MessageUPtr  && message,
    TimeSpan const & timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    // During disconnect , we abort the client which internally close the transport.
    // Request Reply will then return ObjectClosed Error for all request came after client disconnected.
    this->OnSending(message, timeout);
    return AsyncOperation::CreateAndStart<SendRequestAsyncOperation>(
        *this,
       std::move(message),
        timeout,
        callback,
        parent);
  }

ErrorCode ServiceCommunicationClient::EndRequest(
    AsyncOperationSPtr const &  operation,
    MessageUPtr & reply)
{
    return SendRequestAsyncOperation::End(operation, reply);
}

ErrorCode ServiceCommunicationClient::SendOneWay(
    Transport::MessageUPtr && message)
{
    OnSending(message, TimeSpan::MaxValue);
    auto errorcode = transport_->SendOneWay(serverSendTarget_, std::move(message));

    if (!errorcode.IsSuccess() && (ServiceCommunicationHelper::IsCannotConnectErrorDuringUserRequest(errorcode)))
    {
        WriteWarning(TraceType,clientId_, "Error While Sending Message : {0}", errorcode);
        return ErrorCodeValue::ServiceCommunicationCannotConnect;
    }

    return errorcode;
}

void ServiceCommunicationClient::ProcessRequest(
    IServiceCommunicationMessageHandlerPtr const & handler,
    MessageUPtr & message,
    ReceiverContextUPtr & context)
{
    TimeoutHeader timeoutHeader;
    TimeSpan timeout;
    if (message->Headers.TryReadFirst(timeoutHeader))
    {
        timeout = timeoutHeader.Timeout;
    }

    std::wstring clientId;
    Protocol::TryReadClientId(message->Headers, clientId);
    auto operation = AsyncOperation::CreateAndStart<ProcessRequestAsyncOperation>(
        handler,
        clientId,
        std::move(message),
        std::move(context),
        timeout,
        [this](AsyncOperationSPtr const & operation) { return this->OnProcessRequestComplete(operation, false); },
        handler.get_Root()->CreateAsyncOperationRoot());

    this->OnProcessRequestComplete(operation, true);
}

void ServiceCommunicationClient::OnProcessRequestComplete(
    AsyncOperationSPtr const & operation,
    bool expectedCompletedSynchronously)
{
    if (operation->CompletedSynchronously != expectedCompletedSynchronously)
    {
        return;
    }

    MessageUPtr reply;
    ReceiverContextUPtr receiverContext;
    auto error = ProcessRequestAsyncOperation::End(operation, reply, receiverContext);

    if (error.IsSuccess())
    {
        if (!reply)
        {
            reply = std::make_unique<Transport::Message>();
        }

        Protocol::AddError(reply->Headers, ErrorCodeValue::Success);
    }
    else
    {
        if (!reply)
        {
            reply = std::make_unique<Transport::Message>();
        }

        Protocol::AddError(reply->Headers, error.ReadValue());
    }
    receiverContext->Reply(std::move(reply));
}


void  ServiceCommunicationClient::OnDisconnect(ErrorCode const & error)
{
    if (this->TransitionToDisconnected().IsSuccess())
    {
        if (this->eventHandler_.get() != nullptr)
        {
            this->eventHandler_->OnDisconnected(this->serverAddress_, error);
        }
    }

       
}

KBuffer::SPtr ServiceCommunicationClient::CreateSharedHeaders()
{
    auto sharedStream = KtlFabricSerializer::CreateSerializableStream();
    auto status = MessageHeaders::Serialize(*sharedStream, (ActorHeader(Actor::ServiceCommunicationActor)));
    ASSERT_IFNOT(status >= 0, "Failed to serialize ServiceCommunicationActor");
    status = MessageHeaders::Serialize(*sharedStream, ActionHeader(Constants::FabricServiceCommunicationAction));
    ASSERT_IFNOT(status >= 0, "Failed to serialize FabricServiceCommunicationAction");
    status = Protocol::SerializeServiceLocation(*sharedStream, serviceLocation_);
    ASSERT_IFNOT(status >= 0, "Failed to serialize ServiceLocationActorHeader");

    status = Protocol::SerializeClientId(*sharedStream, this->clientId_);
    ASSERT_IFNOT(status >= 0, "Failed to serialize TcpClientIdHeader");

    KBuffer::SPtr buffer;
    status = KtlFabricSerializer::CreateKBufferFromStream(*sharedStream, buffer);
    ASSERT_IFNOT(status >= 0, "Failed to create kbuffer from stream");

    return buffer;
}

void ServiceCommunicationClient::OnSending(MessageUPtr & message, TimeSpan const& timeout)
{
    message->Headers.Replace(TimeoutHeader(timeout));
    message->Headers.Add(FabricActivityHeader(ActivityId()));
    if (this->explicitConnect_) 
    {
        message->Headers.Add(*this->commonMessageHeadersSptr_,false);
    }
    else
    {
        message->Headers.Add(ActorHeader(Actor::ServiceCommunicationActor));
        Protocol::AddServiceLocation(message->Headers, serviceLocation_);
        message->Headers.Add(ActionHeader(Constants::FabricServiceCommunicationAction));
        Protocol::AddClientId(message->Headers, this->clientId_);
    }
}

ErrorCode ServiceCommunicationClient::SetServiceLocation(/* [out] */ std::wstring & transportAddress)
{
    auto index = serverAddress_.find(Constants::ListenAddressPathDelimiter);

    if (index != std::wstring::npos)
    {
        transportAddress = serverAddress_.substr(0, index);
        this->serviceLocation_ = serverAddress_.substr(index + 1);
        return ErrorCodeValue::Success;
    }

    WriteWarning(TraceType,clientId_, "Can't parse endpoint, it is in an incorrect format: {0}", this->serverAddress_);
    return ErrorCodeValue::InvalidAddress;
}
