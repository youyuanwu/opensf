// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "Common/ComImports.h"
#include "api/definitions/InterfacePointers.h"
#include "api/definitions/IServiceCommunicationMessageHandler.h"
#include "Common/BatchJobQueue.h"
#include "Transport/Message.h"
#include "api/wrappers/FabricTransportMessageHeader.h"
#include "api/wrappers/ComFabricTransportMessage.h"
#include "api/wrappers/ComProxyFabricTransportMessageHandler.h"

import std;
import opensf.api.communication;

using namespace Common;
using namespace Api;
using namespace Transport;

class ComProxyFabricTransportMessageHandler::ProcessRequestAsyncOperation : public ComProxyAsyncOperation
{
    DENY_COPY(ProcessRequestAsyncOperation)

public:
    ProcessRequestAsyncOperation(
        /* [in] */ IFabricTransportMessageHandler & comImpl,
        std::wstring const & clientId,
        MessageUPtr && request,
        TimeSpan const & timeout,
        DeleteCallback const & deleteCallback,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
        : ComProxyAsyncOperation(callback, parent)
        , comImpl_(comImpl)
        , clientId_(clientId)
        , request_(std::move(request))
        , timeout_(timeout)
        ,deleteCallback_(deleteCallback)
    {
    }

    virtual ~ProcessRequestAsyncOperation() {}

    static ErrorCode End(AsyncOperationSPtr const & operation, MessageUPtr & reply)
    {
        auto thisPtr = AsyncOperation::End<ProcessRequestAsyncOperation>(operation);
        if (thisPtr->Error.IsSuccess())
        {
            reply = std::move(thisPtr->reply_);
        }
        return thisPtr->Error;
    }

protected:
    DWORD GetDWORDTimeout() { return static_cast<DWORD>(timeout_.TotalMilliseconds()); }

    HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context)
    {
        ComPointer<IFabricTransportMessage> msgCPointer;
        auto hr = ComFabricTransportMessage::Create(std::move(request_), msgCPointer.InitializationAddress());
        if (FAILED(hr)) { return hr; }

        return comImpl_.BeginProcessRequest(
            clientId_.c_str(),
            msgCPointer.GetRawPointer(),
            GetDWORDTimeout(),
            callback,
            context);
    }

    HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context)
    {
        ComPointer<IFabricTransportMessage> replyPointerCptr;
        auto hr = comImpl_.EndProcessRequest(context, replyPointerCptr.InitializationAddress());
        if (SUCCEEDED(hr))
        {
            hr = ComFabricTransportMessage::ToNativeTransportMessage(
                replyPointerCptr.GetRawPointer(),
                deleteCallback_,
                reply_
                );              
            
        }
        return hr;
    }


    IFabricTransportMessageHandler & comImpl_;
    MessageUPtr request_;
    MessageUPtr reply_;
    std::wstring clientId_;
    TimeSpan const timeout_;
    DeleteCallback deleteCallback_;
};
// ********************************************************************************************************************
// ComProxyFabricTransportMessageHandler Implementation
//
ComProxyFabricTransportMessageHandler::ComProxyFabricTransportMessageHandler(
    ComPointer<IFabricTransportMessageHandler> const & comImpl,
    ComPointer<IFabricTransportMessageDisposer> const & comdisposerImpl)
    : IServiceCommunicationMessageHandler()
    , comImpl_(comImpl)
    ,comDisposerImpl_(comdisposerImpl)
{   
}

void ComProxyFabricTransportMessageHandler::Initialize() {

    this->disposeQueue_ = std::make_unique<BatchJobQueue<ComFabricTransportMessageCPtr,
        ComponentRoot>>(
        L"DisposeQueue",
        [this](std::vector<ComFabricTransportMessageCPtr> & items, ComponentRoot &) {
        DisposeMessages(comDisposerImpl_, items);
        },
        *this,
        false,
        2);

}

ComProxyFabricTransportMessageHandler::~ComProxyFabricTransportMessageHandler()
{
}

AsyncOperationSPtr ComProxyFabricTransportMessageHandler::BeginProcessRequest(
    std::wstring const & clientId,
    MessageUPtr && message,
    TimeSpan const & timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    auto operation = AsyncOperation::CreateAndStart<ProcessRequestAsyncOperation>(
        *comImpl_.GetRawPointer(),
        clientId,
        std::move(message),
        timeout,
        [this](ComPointer<IFabricTransportMessage> message) 
        {
            if (!this->disposeQueue_->Enqueue(std::move(message)))
            {//if Enqueue Fails(e.g Queue Full), then Dispose will be called on the same threads
                message->Dispose();
            }
         },
        callback,
        parent);
    return operation;
}

ErrorCode ComProxyFabricTransportMessageHandler::EndProcessRequest(
    AsyncOperationSPtr const &  operation,
    MessageUPtr & reply)
{
    return ProcessRequestAsyncOperation::End(operation, reply);

}

ErrorCode ComProxyFabricTransportMessageHandler::HandleOneWay(
    std::wstring const & clientId,
    MessageUPtr && message)
{
    ComPointer<IFabricTransportMessage> msgCPointer;
    auto hr = ComFabricTransportMessage::Create(std::move(message), msgCPointer.InitializationAddress());
    if (FAILED(hr)) { return ErrorCode::FromHResult(hr); }

    hr = comImpl_->HandleOneWay(
        clientId.c_str(),
        msgCPointer.GetRawPointer());

    return ErrorCode::FromHResult(hr);

}
