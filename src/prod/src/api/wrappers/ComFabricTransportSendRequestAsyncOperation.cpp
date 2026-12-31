// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Transport/ComponentImports.h"
#include "Common/ComImports.h"
#include "api/definitions/InterfacePointers.h"
#include "api/definitions/ICommunicationMessageSender.h"
#include "Transport/Message.h"
#include "api/wrappers/FabricTransportMessageHeader.h"
#include "api/wrappers/ComFabricTransportMessage.h"

module opensf.api.communication;

import std;
import opensf.win32.errors;

namespace Api
{
    static const GUID CLSID_ComFabricTransportSendRequestAsyncOperation =
    { 0xd80af29b, 0xfb0, 0x4c68, { 0x9e, 0xfb, 0xb5, 0x41, 0x58, 0x24, 0x44, 0xf6 } };

    class ComFabricTransportSendRequestAsyncOperation : public  Common::ComAsyncOperationContext
    {
        DENY_COPY(ComFabricTransportSendRequestAsyncOperation);

        COM_INTERFACE_AND_DELEGATE_LIST(
            ComFabricTransportSendRequestAsyncOperation,
            CLSID_ComFabricTransportSendRequestAsyncOperation,
            ComFabricTransportSendRequestAsyncOperation,
            ComAsyncOperationContext)

    public:
        ComFabricTransportSendRequestAsyncOperation(/* [in] */ ICommunicationMessageSenderPtr & impl,
            DeleteCallback const & callback)
            : ComAsyncOperationContext()
            , impl_(impl)
            , request_()
            , reply_()
            , timeout_()
            , deleteCallBack_(callback)
        {
        }

        HRESULT Initialize(
            /* [in] */ IFabricTransportMessage *request,
            /* [in] */ DWORD timeoutInMilliSeconds,
            /* [in] */ IFabricAsyncOperationCallback * callback,
            Common::ComponentRootSPtr const & rootSPtr);

        static HRESULT End(/* [in] */ IFabricAsyncOperationContext * context, /* [out] */ IFabricTransportMessage **reply);

    protected:
        virtual void OnStart(Common::AsyncOperationSPtr const & proxySPtr);

    private:

        void FinishRequest(Common::AsyncOperationSPtr const & operation, bool expectedCompletedSynchronously);

        HRESULT ComAsyncOperationContextEnd();

        ICommunicationMessageSenderPtr impl_;
        Transport::MessageUPtr request_;
        Transport::MessageUPtr reply_;
        Common::TimeSpan timeout_;
        DeleteCallback deleteCallBack_;
    };
}

using namespace std;
using namespace Common;
using namespace Api;
using namespace Transport;

HRESULT ComFabricTransportSendRequestAsyncOperation::Initialize(
    /* [in] */ IFabricTransportMessage *request,
    /* [in] */ DWORD timeoutInMilliSeconds,
    /* [in] */ IFabricAsyncOperationCallback * callback,
    Common::ComponentRootSPtr const & rootSPtr)
{
    HRESULT hr = this->ComAsyncOperationContext::Initialize(rootSPtr, callback);
    if (FAILED(hr)) { return hr; }

    if (timeoutInMilliSeconds == opensf::win32::Infinite)
    {
        timeout_ = TimeSpan::MaxValue;
    }
    else
    {
        timeout_ = TimeSpan::FromMilliseconds(timeoutInMilliSeconds);
    }

    if (request == NULL) { return E_POINTER; }
    hr = ComFabricTransportMessage::ToNativeTransportMessage(request ,deleteCallBack_, request_);

    return hr;
}

HRESULT ComFabricTransportSendRequestAsyncOperation::End(/* [in] */ IFabricAsyncOperationContext * context, /* [out] */ IFabricTransportMessage **reply)
{
    if (context == NULL) { return E_POINTER; }

    ComPointer<ComFabricTransportSendRequestAsyncOperation> thisOperation(context, CLSID_ComFabricTransportSendRequestAsyncOperation);


    HRESULT hr = thisOperation->ComAsyncOperationContextEnd();
    if (SUCCEEDED(hr))
    {
        auto replyCptr = make_com<ComFabricTransportMessage, IFabricTransportMessage>(move(thisOperation->reply_));
        *reply = replyCptr.DetachNoRelease();

    }

    return hr;
}


void ComFabricTransportSendRequestAsyncOperation::OnStart(AsyncOperationSPtr const & proxySPtr)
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

void ComFabricTransportSendRequestAsyncOperation::FinishRequest(AsyncOperationSPtr const & operation, bool expectedCompletedSynchronously)
{
    if (operation->CompletedSynchronously != expectedCompletedSynchronously)
    {
        return;
    }

    auto error = impl_->EndRequest(operation, reply_);

    TryComplete(operation->Parent, error.ToHResult());
}

HRESULT ComFabricTransportSendRequestAsyncOperation::ComAsyncOperationContextEnd()
{
    return ComAsyncOperationContext::End();
}

HRESULT Api::BeginSendRequest(
    ICommunicationMessageSenderPtr & sender, IFabricTransportMessage * message, DeleteCallback const & onDelete,
    DWORD timeout, IFabricAsyncOperationCallback * callback, ComponentRootSPtr const & root,
    IFabricAsyncOperationContext ** context)
{
    auto operation = make_com<ComFabricTransportSendRequestAsyncOperation>(sender, onDelete);
    auto hr = operation->Initialize(message, timeout, callback, root);
    if (FAILED(hr)) { return hr; }
    return ComAsyncOperationContext::StartAndDetach(move(operation), context);
}

HRESULT Api::EndSendRequest(IFabricAsyncOperationContext * context, IFabricTransportMessage ** reply)
{
    return ComFabricTransportSendRequestAsyncOperation::End(context, reply);
}
