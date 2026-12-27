// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <FabricServiceCommunication_.h>
#include "Common/ComUnknownBase.h"
#include "Common/TimeSpan.h"
#include "api/definitions/InterfacePointers.h"
#include "Common/ComProxyAsyncOperation.h"
#include "api/definitions/IServiceConnectionHandler.h"
#include "api/definitions/IClientConnection.h"
#include "api/wrappers/ComFabricClientConnection.h"

module opensf.api.communication;

import std;
import opensf.api.proxies;

namespace Api
{
    class ComProxyServiceConnectionHandler :
        public Common::ComponentRoot,
        public IServiceConnectionHandler
    {
        DENY_COPY(ComProxyServiceConnectionHandler);

    public:
        ComProxyServiceConnectionHandler(Common::ComPointer<IFabricServiceConnectionHandler> const & comImpl);

        virtual ~ComProxyServiceConnectionHandler();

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
        Common::ComPointer<IFabricServiceConnectionHandler> const comImpl_;
    };
}

using namespace std;
using namespace Common;
using namespace Api;

// ********************************************************************************************************************
// ComProxyServiceConnectionHandler  Implementation
//
class ComProxyServiceConnectionHandler::DisconnectAsyncOperation : public ComProxyAsyncOperation
{
    DENY_COPY(DisconnectAsyncOperation)

public:
    DisconnectAsyncOperation(
        __in IFabricServiceConnectionHandler & comImpl,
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


    IFabricServiceConnectionHandler & comImpl_;
    wstring clientId_;
    TimeSpan const timeout_;
};

class ComProxyServiceConnectionHandler::ConnectAsyncOperation : public ComProxyAsyncOperation
{
    DENY_COPY(ConnectAsyncOperation)

public:
    ConnectAsyncOperation(
        __in IFabricServiceConnectionHandler & comImpl,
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
        ComPointer<IFabricClientConnection> clientConnectionCPTr = make_com<ComFabricClientConnection,IFabricClientConnection>(clientConnection_);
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


    IFabricServiceConnectionHandler & comImpl_;
    IClientConnectionPtr clientConnection_;
    TimeSpan const timeout_;
};
ComProxyServiceConnectionHandler::ComProxyServiceConnectionHandler(
    ComPointer<IFabricServiceConnectionHandler > const & comImpl)
    : ComponentRoot(),
    IServiceConnectionHandler(),
    comImpl_(comImpl)
{
}

ComProxyServiceConnectionHandler::~ComProxyServiceConnectionHandler()
{
}

AsyncOperationSPtr ComProxyServiceConnectionHandler::BeginProcessConnect(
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

ErrorCode ComProxyServiceConnectionHandler::EndProcessConnect(
    AsyncOperationSPtr const &  operation)
{
    return ConnectAsyncOperation::End(operation);

}

AsyncOperationSPtr ComProxyServiceConnectionHandler::BeginProcessDisconnect(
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

ErrorCode ComProxyServiceConnectionHandler::EndProcessDisconnect(
    AsyncOperationSPtr const &  operation)
{
    return DisconnectAsyncOperation::End(operation);

}

IServiceConnectionHandlerPtr Api::CreateConnectionHandler(IFabricServiceConnectionHandler * handler)
{
    return CreateRootedProxy<IServiceConnectionHandler, ComProxyServiceConnectionHandler>(handler);
}
