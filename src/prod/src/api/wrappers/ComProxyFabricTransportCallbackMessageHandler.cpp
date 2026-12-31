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
#include "api/wrappers/FabricTransportMessageHeader.h"
#include "api/wrappers/ComFabricTransportMessage.h"

module opensf.api.communication;

import std;
import opensf.api.proxies;

namespace Api
{
    class ComProxyFabricTransportCallbackMessageHandler :
        public Common::ComponentRoot,
        public IServiceCommunicationMessageHandler
    {
        DENY_COPY(ComProxyFabricTransportCallbackMessageHandler);

    public:
        ComProxyFabricTransportCallbackMessageHandler(Common::ComPointer<IFabricTransportCallbackMessageHandler> const & comImpl);
        virtual ~ComProxyFabricTransportCallbackMessageHandler();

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
        Common::ComPointer<IFabricTransportCallbackMessageHandler>  comImpl_;
    };
}

using namespace std;
using namespace Common;
using namespace Api;
using namespace Transport;

// ********************************************************************************************************************
// ComProxyFabricTransportCallbackMessageHandler Implementation
//
ComProxyFabricTransportCallbackMessageHandler::ComProxyFabricTransportCallbackMessageHandler(
    ComPointer<IFabricTransportCallbackMessageHandler> const & comImpl)
    : IServiceCommunicationMessageHandler()
    , comImpl_(comImpl)
{
}


ComProxyFabricTransportCallbackMessageHandler::~ComProxyFabricTransportCallbackMessageHandler()
{
}
AsyncOperationSPtr ComProxyFabricTransportCallbackMessageHandler::BeginProcessRequest(
    wstring const &,
    MessageUPtr &&,
    TimeSpan const &,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    Assert::TestAssert("Not implemented");
    return AsyncOperation::CreateAndStart<CompletedAsyncOperation>(ErrorCodeValue::NotImplemented, callback, parent);
}

ErrorCode ComProxyFabricTransportCallbackMessageHandler::EndProcessRequest(
    AsyncOperationSPtr const & asyncOperation,
    MessageUPtr &)
{
    Assert::TestAssert("Not implemented");
    return AsyncOperation::End<CompletedAsyncOperation>(asyncOperation)->Error;
}

ErrorCode ComProxyFabricTransportCallbackMessageHandler::HandleOneWay(
    wstring const & ,
    MessageUPtr && message)
{
    ComPointer<IFabricTransportMessage> msgCPointer;
    auto hr = ComFabricTransportMessage::Create(move(message), msgCPointer.InitializationAddress());
    if (FAILED(hr)) { return ErrorCode::FromHResult(hr); }

    hr = comImpl_->HandleOneWay(
        msgCPointer.GetRawPointer());

    return ErrorCode::FromHResult(hr);

}

IServiceCommunicationMessageHandlerPtr Api::CreateMessageHandler(IFabricTransportCallbackMessageHandler * handler)
{
    return CreateRootedProxy<IServiceCommunicationMessageHandler, ComProxyFabricTransportCallbackMessageHandler>(handler);
}
