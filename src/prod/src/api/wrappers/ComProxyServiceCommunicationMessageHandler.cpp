// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Transport/ComponentImports.h"
#include "Common/ComImports.h"
#include "api/definitions/InterfacePointers.h"
#include "api/definitions/IServiceCommunicationMessageHandler.h"
#include "Transport/Message.h"
#include "api/wrappers/TcpServiceMessageHeaders.h"
#include "api/wrappers/ComFabricServiceCommunicationMessage.h"

module opensf.api.communication;

import std;
import opensf.api.proxies;

namespace Api
{
    class ComProxyServiceCommunicationMessageHandler :
        public Common::ComponentRoot,
        public IServiceCommunicationMessageHandler
    {
        DENY_COPY(ComProxyServiceCommunicationMessageHandler);

    public:
        ComProxyServiceCommunicationMessageHandler(Common::ComPointer<IFabricCommunicationMessageHandler> const & comImpl);
        virtual ~ComProxyServiceCommunicationMessageHandler();

        virtual Common::AsyncOperationSPtr BeginProcessRequest(
            std::wstring const & clientId,
            Transport::MessageUPtr && message,
            Common::TimeSpan const & timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);

        virtual Common::ErrorCode EndProcessRequest(
            Common::AsyncOperationSPtr const &  operation,
            Transport::MessageUPtr & reply);

        virtual Common::ErrorCode HandleOneWay(
            std::wstring const & clientId,
            Transport::MessageUPtr && message);

        virtual void Release()
        {
        }

        virtual void Initialize() {
            //no-op
            //Needed for V2 Stack
        }

    private:
        class ProcessRequestAsyncOperation;
        Common::ComPointer<IFabricCommunicationMessageHandler>  comImpl_;
    };
}

using namespace Common;
using namespace Api;
using namespace Transport;

class ComProxyServiceCommunicationMessageHandler::ProcessRequestAsyncOperation : public ComProxyAsyncOperation
{
    DENY_COPY(ProcessRequestAsyncOperation)

public:
    ProcessRequestAsyncOperation(
        /* [in] */ IFabricCommunicationMessageHandler & comImpl,
        std::wstring const & clientId,
        MessageUPtr && request,
        TimeSpan const & timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
        : ComProxyAsyncOperation(callback, parent)
        , comImpl_(comImpl)
        , clientId_(clientId)
        , request_(std::move(request))
        , timeout_(timeout)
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
        ComPointer<IFabricServiceCommunicationMessage> msgCPointer;
        auto hr = ComFabricServiceCommunicationMessage::Create(request_, msgCPointer.InitializationAddress());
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
        ComPointer<IFabricServiceCommunicationMessage> replyPointerCptr;
        auto hr = comImpl_.EndProcessRequest(context, replyPointerCptr.InitializationAddress());
        if (SUCCEEDED(hr))
        {
            hr = ComFabricServiceCommunicationMessage::ToNativeTransportMessage(
                replyPointerCptr.GetRawPointer(),
                reply_);
        }
        return hr;
    }


    IFabricCommunicationMessageHandler & comImpl_;
    MessageUPtr request_;
    MessageUPtr reply_;
    std::wstring clientId_;
    TimeSpan const timeout_;
};

// ********************************************************************************************************************
// ComProxyServiceCommunicationMessageHandler Implementation
//
ComProxyServiceCommunicationMessageHandler::ComProxyServiceCommunicationMessageHandler(
    ComPointer<IFabricCommunicationMessageHandler> const & comImpl)
    : IServiceCommunicationMessageHandler()
    , comImpl_(comImpl)
{
}


ComProxyServiceCommunicationMessageHandler::~ComProxyServiceCommunicationMessageHandler()
{
}

AsyncOperationSPtr ComProxyServiceCommunicationMessageHandler::BeginProcessRequest(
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
        callback,
        parent);
    return operation;

}

ErrorCode ComProxyServiceCommunicationMessageHandler::EndProcessRequest(
    AsyncOperationSPtr const &  operation,
    MessageUPtr & reply)
{
    return ProcessRequestAsyncOperation::End(operation, reply);
}

ErrorCode ComProxyServiceCommunicationMessageHandler::HandleOneWay(
    std::wstring const & clientId,
    MessageUPtr && message)
{
    ComPointer<IFabricServiceCommunicationMessage> msgCPointer;
    auto hr = ComFabricServiceCommunicationMessage::Create(message, msgCPointer.InitializationAddress());
    if (FAILED(hr)) { return ErrorCode::FromHResult(hr); }

    hr = comImpl_->HandleOneWay(
        clientId.c_str(),
        msgCPointer.GetRawPointer());

    return ErrorCode::FromHResult(hr);
}

IServiceCommunicationMessageHandlerPtr Api::CreateMessageHandler(IFabricCommunicationMessageHandler * handler)
{
    return CreateRootedProxy<IServiceCommunicationMessageHandler, ComProxyServiceCommunicationMessageHandler>(handler);
}
