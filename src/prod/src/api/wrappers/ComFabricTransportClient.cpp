// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <FabricTransport_.h>
#include "Common/ComUnknownBase.h"
#include "api/definitions/InterfacePointers.h"
#include "Common/ComComponentRoot.h"
#include "api/definitions/IServiceCommunicationClient.h"
#include "Common/ScopedHeap.h"
#include "Transport/Message.h"
#include "api/wrappers/FabricTransportMessageHeader.h"
#include "api/wrappers/ComFabricTransportMessage.h"
#include "api/wrappers/ComFabricTransportClient.h"

import std;
import opensf.api.communication;

using namespace std;
using namespace Common;
using namespace Api;
using namespace Transport;

ComFabricTransportClient::ComFabricTransportClient(
    IServiceCommunicationClientPtr const & impl,
    DeleteCallback const & deleteCallback)
    :ComUnknownBase(),
    impl_(impl),
    deleteCallBack_(deleteCallback)
{    
   
}

ComFabricTransportClient::~ComFabricTransportClient()
{
    //We need to call Close on Client Object,so that demuxer doesn't holds anymore the ServiceCommnicationClient root. 
    //Demuxer increments  the Client refCount in Open Api and decrements in closeApi.
    impl_->CloseClient();
}

HRESULT ComFabricTransportClient::BeginRequest(
    /* [in] */IFabricTransportMessage *message,
    /* [in] */ DWORD timeoutMilliseconds,
    /* [in] */ IFabricAsyncOperationCallback * callback,
    /* [out, retval] */ IFabricAsyncOperationContext ** context)
{
    ComPointer<IUnknown> rootCPtr;
    HRESULT hr = this->QueryInterface(IID_IUnknown, (void**)rootCPtr.InitializationAddress());
    if (FAILED(hr)) { return hr; }

    auto rootSPtr = make_shared<ComComponentRoot<IUnknown>>(move(rootCPtr));

    auto senderImpl = RootedObjectPointer<ICommunicationMessageSender>(impl_.get(), impl_.get_Root());
    return ComUtility::OnPublicApiReturn(BeginSendRequest(
        senderImpl, message, deleteCallBack_, timeoutMilliseconds, callback, rootSPtr, context));
}


HRESULT ComFabricTransportClient::EndRequest(
    /* [in] */ IFabricAsyncOperationContext * context,
    /* [out, retval] */ IFabricTransportMessage **message)
{
    return ComUtility::OnPublicApiReturn(EndSendRequest(context, message));
}


HRESULT ComFabricTransportClient::Send(
    IFabricTransportMessage *message)
{
    MessageUPtr msg;
    HRESULT hr = ComFabricTransportMessage::ToNativeTransportMessage(message, deleteCallBack_, msg);

    if (FAILED(hr))
    {
        return ComUtility::OnPublicApiReturn(hr);
    }

    auto error = impl_->SendOneWay(move(msg));

    return ComUtility::OnPublicApiReturn(error.ToHResult());
}

void ComFabricTransportClient::Abort(void)
{
    impl_->AbortClient();
}

HRESULT ComFabricTransportClient::BeginOpen(
    /* [in] */ DWORD timeoutMilliseconds,
    /* [in] */ IFabricAsyncOperationCallback * callback,
    /* [out, retval] */ IFabricAsyncOperationContext ** context)
{
    ComPointer<IUnknown> rootCPtr;
    HRESULT hr = this->QueryInterface(IID_IUnknown, (void**)rootCPtr.InitializationAddress());
    if (FAILED(hr)) { return hr; }

    auto rootSPtr = make_shared<ComComponentRoot<IUnknown>>(move(rootCPtr));

    auto senderImpl = RootedObjectPointer<IServiceCommunicationClient>(impl_.get(), impl_.get_Root());
    return ComUtility::OnPublicApiReturn(BeginTransportOpen(
        senderImpl, timeoutMilliseconds, callback, rootSPtr, context));
}

HRESULT ComFabricTransportClient::EndOpen(
    /* [in] */   IFabricAsyncOperationContext * context)
{
    return ComUtility::OnPublicApiReturn(EndTransportOpen(context));
}

HRESULT ComFabricTransportClient::BeginClose(
    /* [in] */  DWORD timeoutMilliseconds,
    /* [in] */  IFabricAsyncOperationCallback * callback,
    /* [out, retval] */  IFabricAsyncOperationContext ** context)
{
    ComPointer<IUnknown> rootCPtr;
    HRESULT hr = this->QueryInterface(IID_IUnknown, (void**)rootCPtr.InitializationAddress());
    if (FAILED(hr)) { return hr; }

    auto rootSPtr = make_shared<ComComponentRoot<IUnknown>>(move(rootCPtr));

    auto senderImpl = RootedObjectPointer<IServiceCommunicationClient>(impl_.get(), impl_.get_Root());
    return ComUtility::OnPublicApiReturn(BeginTransportClose(
        senderImpl, timeoutMilliseconds, callback, rootSPtr, context));
}

HRESULT ComFabricTransportClient::EndClose(
    /* [in] */  IFabricAsyncOperationContext * context)
{
    return ComUtility::OnPublicApiReturn(EndTransportClose(context));

}
