// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <FabricServiceCommunication_.h>
#include "Common/ComUnknownBase.h"
#include "api/definitions/InterfacePointers.h"
#include "Common/ComComponentRoot.h"
#include "api/definitions/IClientConnection.h"
#include "Common/ScopedHeap.h"
#include "Transport/Message.h"
#include "api/wrappers/TcpServiceMessageHeaders.h"
#include "api/wrappers/ComFabricServiceCommunicationMessage.h"
#include "api/wrappers/ComFabricClientConnection.h"

import std;
import opensf.api.communication;

using namespace std;
using namespace Common;
using namespace Api;
using namespace Transport;

ComFabricClientConnection::ComFabricClientConnection(IClientConnectionPtr const & impl)
: IFabricClientConnection(),
ComUnknownBase(),
impl_(impl)
{
}

HRESULT  ComFabricClientConnection::BeginRequest(
    /* [in] */ IFabricServiceCommunicationMessage *message,
    /* [in] */ DWORD timeoutMilliseconds,
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{

    ComPointer<IUnknown> rootCPtr;
    HRESULT hr = this->QueryInterface(IID_IUnknown, (void**)rootCPtr.InitializationAddress());
    if (FAILED(hr)) { return hr; }

    auto rootSPtr = make_shared<ComComponentRoot<IUnknown>>(move(rootCPtr));

    auto senderImpl = RootedObjectPointer<ICommunicationMessageSender>(impl_.get(), impl_.get_Root());
    return ComUtility::OnPublicApiReturn(BeginSendRequest(
        senderImpl, message, timeoutMilliseconds, callback, rootSPtr, context));
}

HRESULT  ComFabricClientConnection::EndRequest(
    /* [in] */ IFabricAsyncOperationContext *context,
    /* [retval][out] */ IFabricServiceCommunicationMessage **reply)
{
    return ComUtility::OnPublicApiReturn(EndSendRequest(context, reply));
}

HRESULT  ComFabricClientConnection::SendMessage(
    /* [in] */ IFabricServiceCommunicationMessage *message)
{
    MessageUPtr msg;
    auto    hr = ComFabricServiceCommunicationMessage::ToNativeTransportMessage(message, msg);
    if (FAILED(hr))
    {
        return ComUtility::OnPublicApiReturn(hr);
    }
    auto error = impl_->SendOneWay(move(msg));
    return ComUtility::OnPublicApiReturn(error.ToHResult());
}

COMMUNICATION_CLIENT_ID  ComFabricClientConnection::get_ClientId()
{
    return impl_->Get_ClientId().c_str();
}
