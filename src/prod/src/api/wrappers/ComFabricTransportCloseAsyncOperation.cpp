// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <FabricTransport_.h>
#include "Common/ComUnknownBase.h"
#include "Common/TimeSpan.h"
#include "api/definitions/InterfacePointers.h"
#include "Common/ComAsyncOperationContext.h"
#include "api/definitions/IServiceCommunicationClient.h"

module opensf.api.communication;

import std;

namespace Api
{
    // {7250081A-B694-4DF5-BA77-F03A59B38003}
    static const GUID CLSID_ComFabricTransportCloseAsyncOperation =
    { 0x7250081a, 0xb694, 0x4df5,{ 0xba, 0x77, 0xf0, 0x3a, 0x59, 0xb3, 0x80, 0x3 } };

    class ComFabricTransportCloseAsyncOperation : public  Common::ComAsyncOperationContext
    {
        DENY_COPY(ComFabricTransportCloseAsyncOperation);

        COM_INTERFACE_AND_DELEGATE_LIST(
            ComFabricTransportCloseAsyncOperation,
            CLSID_ComFabricTransportCloseAsyncOperation,
            ComFabricTransportCloseAsyncOperation,
            ComAsyncOperationContext)

    public:
        ComFabricTransportCloseAsyncOperation(__in IServiceCommunicationClientPtr & impl)
            : ComAsyncOperationContext()
            , impl_(impl)
            , timeout_()
        {
        }

        HRESULT Initialize(
            __in DWORD timeoutInMilliSeconds,
            __in IFabricAsyncOperationCallback * callback,
            Common::ComponentRootSPtr const & rootSPtr);

        static HRESULT End(__in IFabricAsyncOperationContext * context);

    protected:
        virtual void OnStart(Common::AsyncOperationSPtr const & proxySPtr);

    private:

        void FinishRequest(Common::AsyncOperationSPtr const & operation, bool expectedCompletedSynchronously);

        HRESULT ComAsyncOperationContextEnd();

        IServiceCommunicationClientPtr impl_;
        Common::TimeSpan timeout_;
    };
}

using namespace std;
using namespace Common;
using namespace Api;

HRESULT ComFabricTransportCloseAsyncOperation::Initialize(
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

    return hr;
}

HRESULT ComFabricTransportCloseAsyncOperation::End(__in IFabricAsyncOperationContext * context)
{
    if (context == NULL) { return E_POINTER; }

    ComPointer<ComFabricTransportCloseAsyncOperation> thisOperation(context, CLSID_ComFabricTransportCloseAsyncOperation);


    HRESULT hr = thisOperation->ComAsyncOperationContextEnd();

    return hr;
}


void ComFabricTransportCloseAsyncOperation::OnStart(AsyncOperationSPtr const & proxySPtr)
{
    auto operation = impl_->BeginClose(
        timeout_,
        [this](AsyncOperationSPtr const & operation)
    {
        this->FinishRequest(operation, false);
    },
        proxySPtr);

    this->FinishRequest(operation, true);
}

void ComFabricTransportCloseAsyncOperation::FinishRequest(AsyncOperationSPtr const & operation, bool expectedCompletedSynchronously)
{
    if (operation->CompletedSynchronously != expectedCompletedSynchronously)
    {
        return;
    }

    auto error = impl_->EndClose(operation);

    TryComplete(operation->Parent, error.ToHResult());
}

HRESULT ComFabricTransportCloseAsyncOperation::ComAsyncOperationContextEnd()
{
    return ComAsyncOperationContext::End();
}

HRESULT Api::BeginTransportClose(
    IServiceCommunicationClientPtr & client,
    DWORD timeout, IFabricAsyncOperationCallback * callback, ComponentRootSPtr const & root,
    IFabricAsyncOperationContext ** context)
{
    auto operation = make_com<ComFabricTransportCloseAsyncOperation>(client);
    auto hr = operation->Initialize(timeout, callback, root);
    if (FAILED(hr)) { return hr; }
    return ComAsyncOperationContext::StartAndDetach(move(operation), context);
}

HRESULT Api::EndTransportClose(IFabricAsyncOperationContext * context)
{
    return ComFabricTransportCloseAsyncOperation::End(context);
}
