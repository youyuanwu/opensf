// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <FabricTransport_.h>
#include "Common/ComUnknownBase.h"
#include "Common/TimeSpan.h"
#include "api/definitions/InterfacePointers.h"
#include "Common/ComProxyAsyncOperation.h"
#include "api/definitions/IServiceConnectionHandler.h"
#include "api/definitions/IClientConnection.h"
#include "api/wrappers/ComFabricTransportClientConnection.h"

module opensf.api.communication;

import std;
import opensf.api.proxies;

namespace Api
{
    class ComProxyFabricTransportConnectionHandler :
        public Common::ComponentRoot,
        public IServiceConnectionHandler
    {
        DENY_COPY(ComProxyFabricTransportConnectionHandler);

    public:
        ComProxyFabricTransportConnectionHandler(Common::ComPointer<IFabricTransportConnectionHandler> const & comImpl);

        virtual ~ComProxyFabricTransportConnectionHandler();

        //
        // IServiceConnectionHandler
        //
        Common::AsyncOperationSPtr BeginProcessConnect(
            IClientConnectionPtr clientConnection,
            Common::TimeSpan const & timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);

        Common::ErrorCode EndProcessConnect(
            Common::AsyncOperationSPtr const &  operation);

        Common::AsyncOperationSPtr BeginProcessDisconnect(
            std::wstring const & clientId,
            Common::TimeSpan const & timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);

        Common::ErrorCode EndProcessDisconnect(
            Common::AsyncOperationSPtr const &  operation);

    private:
        class ConnectAsyncOperation;
        class DisconnectAsyncOperation;
        Common::ComPointer<IFabricTransportConnectionHandler> const comImpl_;
    };
}

using namespace std;
using namespace Common;
using namespace Api;

// ********************************************************************************************************************
// ComProxyFabricTransportConnectionHandler  Implementation
//
class ComProxyFabricTransportConnectionHandler::DisconnectAsyncOperation : public ComProxyAsyncOperation
{
    DENY_COPY(DisconnectAsyncOperation)

public:
    DisconnectAsyncOperation(
        __in IFabricTransportConnectionHandler & comImpl,
        wstring clientId,
        TimeSpan const & timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
        : ComProxyAsyncOperation(callback, parent)
        , comImpl_(comImpl)
        , timeout_(timeout)
        , clientId_(clientId)
    {
    }

    virtual ~DisconnectAsyncOperation() {}

    static ErrorCode End(AsyncOperationSPtr const & operation)
    {
        auto thisPtr = AsyncOperation::End<DisconnectAsyncOperation>(operation);

        return thisPtr->Error;
    }

protected:
    DWORD GetDWORDTimeout() { return static_cast<DWORD>(timeout_.TotalMilliseconds()); }

    HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context)
    {
        return comImpl_.BeginProcessDisconnect(
            clientId_.c_str(),
            GetDWORDTimeout(),
            callback,
            context);
    }

    HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context)
    {
        auto hr = comImpl_.EndProcessDisconnect(context);
        return hr;
    }


    IFabricTransportConnectionHandler & comImpl_;
    wstring clientId_;
    TimeSpan const timeout_;
};

class ComProxyFabricTransportConnectionHandler::ConnectAsyncOperation : public ComProxyAsyncOperation
{
    DENY_COPY(ConnectAsyncOperation)

public:
    ConnectAsyncOperation(
        __in IFabricTransportConnectionHandler & comImpl,
        IClientConnectionPtr clientConnection,
        TimeSpan const & timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
        : ComProxyAsyncOperation(callback, parent)
        , comImpl_(comImpl)
        , timeout_(timeout)
        , clientConnection_(clientConnection)
    {
    }

    virtual ~ConnectAsyncOperation() {}

    static ErrorCode End(AsyncOperationSPtr const & operation)
    {
        auto thisPtr = AsyncOperation::End<ConnectAsyncOperation>(operation);

        return thisPtr->Error;
    }

protected:
    DWORD GetDWORDTimeout() { return static_cast<DWORD>(timeout_.TotalMilliseconds()); }

    HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context)
    {
        ComPointer<IFabricTransportClientConnection> clientConnectionCPTr = make_com<ComFabricTransportClientConnection, IFabricTransportClientConnection>(clientConnection_);
        return comImpl_.BeginProcessConnect(
            clientConnectionCPTr.GetRawPointer(),
            GetDWORDTimeout(),
            callback,
            context);
    }

    HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context)
    {
        auto hr = comImpl_.EndProcessConnect(context);

        return hr;
    }


    IFabricTransportConnectionHandler & comImpl_;
    IClientConnectionPtr clientConnection_;
    TimeSpan const timeout_;
};
ComProxyFabricTransportConnectionHandler::ComProxyFabricTransportConnectionHandler(
    ComPointer<IFabricTransportConnectionHandler > const & comImpl)
    : ComponentRoot(),
    IServiceConnectionHandler(),
    comImpl_(comImpl)
{
}

ComProxyFabricTransportConnectionHandler::~ComProxyFabricTransportConnectionHandler()
{
}

AsyncOperationSPtr ComProxyFabricTransportConnectionHandler::BeginProcessConnect(
    IClientConnectionPtr clientConnection,
    TimeSpan const & timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    return  AsyncOperation::CreateAndStart<ConnectAsyncOperation>(
        *comImpl_.GetRawPointer(),
        clientConnection,
        timeout,
        callback,
        parent);
}

ErrorCode ComProxyFabricTransportConnectionHandler::EndProcessConnect(
    AsyncOperationSPtr const &  operation)
{
    return ConnectAsyncOperation::End(operation);

}

AsyncOperationSPtr ComProxyFabricTransportConnectionHandler::BeginProcessDisconnect(
    std::wstring const & clientId,
    TimeSpan const & timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    return  AsyncOperation::CreateAndStart<DisconnectAsyncOperation>(
        *comImpl_.GetRawPointer(),
        clientId,
        timeout,
        callback,
        parent);
}

ErrorCode ComProxyFabricTransportConnectionHandler::EndProcessDisconnect(
    AsyncOperationSPtr const &  operation)
{
    return DisconnectAsyncOperation::End(operation);

}

IServiceConnectionHandlerPtr Api::CreateConnectionHandler(IFabricTransportConnectionHandler * handler)
{
    return CreateRootedProxy<IServiceConnectionHandler, ComProxyFabricTransportConnectionHandler>(handler);
}
