// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <FabricServiceCommunication_.h>
#include "Common/ComUnknownBase.h"
#include "Common/TimeSpan.h"
#include "api/definitions/InterfacePointers.h"
#include "Common/ComAsyncOperationContext.h"
#include "api/definitions/ICommunicationMessageSender.h"
#include "Common/ScopedHeap.h"
#include "Transport/Message.h"
#include "api/wrappers/TcpServiceMessageHeaders.h"
#include "api/wrappers/ComFabricServiceCommunicationMessage.h"

module opensf.api.communication;

import std;

namespace Api
{
    static const GUID CLSID_SendRequestAsyncOperation =
    { 0xd80af29b, 0xfb0, 0x4c68, { 0x9e, 0xfb, 0xb5, 0x41, 0x58, 0x24, 0x44, 0xf6 } };

    class ComFabricSendRequestAsyncOperation : public  Common::ComAsyncOperationContext
    {
        DENY_COPY(ComFabricSendRequestAsyncOperation);

        COM_INTERFACE_AND_DELEGATE_LIST(
            ComFabricSendRequestAsyncOperation,
            CLSID_SendRequestAsyncOperation,
            ComFabricSendRequestAsyncOperation,
            ComAsyncOperationContext)

    public:
        ComFabricSendRequestAsyncOperation(__in ICommunicationMessageSenderPtr & impl)
            : ComAsyncOperationContext()
            , impl_(impl)
            , request_()
            , reply_()
            , timeout_()
        {
        }

        HRESULT Initialize(
            __in IFabricServiceCommunicationMessage *request,
            __in DWORD timeoutInMilliSeconds,
            __in IFabricAsyncOperationCallback * callback,
            Common::ComponentRootSPtr const & rootSPtr);

        static HRESULT End(__in IFabricAsyncOperationContext * context, __out IFabricServiceCommunicationMessage **reply);

    protected:
        virtual void OnStart(Common::AsyncOperationSPtr const & proxySPtr);

    private:

        void FinishRequest(Common::AsyncOperationSPtr const & operation, bool expectedCompletedSynchronously);

        HRESULT ComAsyncOperationContextEnd();

        ICommunicationMessageSenderPtr impl_;
        Transport::MessageUPtr request_;
        Transport::MessageUPtr reply_;
        Common::TimeSpan timeout_;
    };
}

using namespace std;
using namespace Common;
using namespace Api;
using namespace Transport;

HRESULT ComFabricSendRequestAsyncOperation::Initialize(
    __in IFabricServiceCommunicationMessage *request,
    __in DWORD timeoutInMilliSeconds,
    __in IFabricAsyncOperationCallback * callback,
    Common::ComponentRootSPtr const & rootSPtr)
{
    HRESULT hr = this->ComAsyncOperationContext::Initialize(rootSPtr, callback);
    if (FAILED(hr)) { return hr; }

    if (timeoutInMilliSeconds == INFINITE)
    {
        timeout_ = TimeSpan::MaxValue;
    }
    else
    {
        timeout_ = TimeSpan::FromMilliseconds(timeoutInMilliSeconds);
    }

    if (request == NULL) { return E_POINTER; }
    hr = ComFabricServiceCommunicationMessage::ToNativeTransportMessage(request, request_);

    return hr;
}

HRESULT ComFabricSendRequestAsyncOperation::End(__in IFabricAsyncOperationContext * context, __out IFabricServiceCommunicationMessage **reply)
{
    if (context == NULL) { return E_POINTER; }

    ComPointer<ComFabricSendRequestAsyncOperation> thisOperation(context, CLSID_SendRequestAsyncOperation);


    HRESULT hr = thisOperation->ComAsyncOperationContextEnd();
    if (SUCCEEDED(hr))
    {
        auto replyCptr = make_com<ComFabricServiceCommunicationMessage, IFabricServiceCommunicationMessage>(thisOperation->reply_);
        *reply = replyCptr.DetachNoRelease();

    }

    return hr;
}


void ComFabricSendRequestAsyncOperation::OnStart(AsyncOperationSPtr const & proxySPtr)
{
    auto operation = impl_->BeginRequest(
        move(request_),
        timeout_,
        [this](AsyncOperationSPtr const & operation)
    {
        this->FinishRequest(operation, false);
    },
        proxySPtr);

    this->FinishRequest(operation, true);
}

void ComFabricSendRequestAsyncOperation::FinishRequest(AsyncOperationSPtr const & operation, bool expectedCompletedSynchronously)
{
    if (operation->CompletedSynchronously != expectedCompletedSynchronously)
    {
        return;
    }

    auto error = impl_->EndRequest(operation, reply_);

    TryComplete(operation->Parent, error.ToHResult());
}

HRESULT ComFabricSendRequestAsyncOperation::ComAsyncOperationContextEnd()
{
    return ComAsyncOperationContext::End();
}

HRESULT Api::BeginSendRequest(
    ICommunicationMessageSenderPtr & sender, IFabricServiceCommunicationMessage * message,
    DWORD timeout, IFabricAsyncOperationCallback * callback, ComponentRootSPtr const & root,
    IFabricAsyncOperationContext ** context)
{
    auto operation = make_com<ComFabricSendRequestAsyncOperation>(sender);
    auto hr = operation->Initialize(message, timeout, callback, root);
    if (FAILED(hr)) { return hr; }
    return ComAsyncOperationContext::StartAndDetach(move(operation), context);
}

HRESULT Api::EndSendRequest(IFabricAsyncOperationContext * context, IFabricServiceCommunicationMessage ** reply)
{
    return ComFabricSendRequestAsyncOperation::End(context, reply);
}
