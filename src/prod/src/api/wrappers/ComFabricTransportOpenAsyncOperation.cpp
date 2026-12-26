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
    static const GUID CLSID_ComFabricTransportOpenAsyncOperation =
    { 0xd80af29b, 0xfb0, 0x4c68, { 0x9e, 0xfb, 0xb5, 0x41, 0x58, 0x24, 0x44, 0xf6 } };

    class ComFabricTransportOpenAsyncOperation : public  Common::ComAsyncOperationContext
    {
        DENY_COPY(ComFabricTransportOpenAsyncOperation);

        COM_INTERFACE_AND_DELEGATE_LIST(
            ComFabricTransportOpenAsyncOperation,
            CLSID_ComFabricTransportOpenAsyncOperation,
            ComFabricTransportOpenAsyncOperation,
            ComAsyncOperationContext)

    public:
        ComFabricTransportOpenAsyncOperation(__in IServiceCommunicationClientPtr & impl)
            : ComAsyncOperationContext()
            , impl_(impl)
            , timeout_()
        {
        }

        HRESULT Initialize(
            __in DWORD timeoutInMilliSeconds,
            __in IFabricAsyncOperationCallback * callback,
            Common::ComponentRootSPtr const & rootSPtr);

        static HRESULT End(IFabricAsyncOperationContext * context);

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

HRESULT ComFabricTransportOpenAsyncOperation::Initialize(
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

HRESULT ComFabricTransportOpenAsyncOperation::End(__in IFabricAsyncOperationContext * context)
{
    if (context == NULL) { return E_POINTER; }

    ComPointer<ComFabricTransportOpenAsyncOperation> thisOperation(context, CLSID_ComFabricTransportOpenAsyncOperation);


    HRESULT hr = thisOperation->ComAsyncOperationContextEnd();
  
    return hr;
}


void ComFabricTransportOpenAsyncOperation::OnStart(AsyncOperationSPtr const & proxySPtr)
{
    auto operation = impl_->BeginOpen(
        timeout_,
        [this](AsyncOperationSPtr const & operation)
    {
        this->FinishRequest(operation, false);
    },
        proxySPtr);

    this->FinishRequest(operation, true);
}

void ComFabricTransportOpenAsyncOperation::FinishRequest(AsyncOperationSPtr const & operation, bool expectedCompletedSynchronously)
{
    if (operation->CompletedSynchronously != expectedCompletedSynchronously)
    {
        return;
    }

    auto error = impl_->EndOpen(operation);

    TryComplete(operation->Parent, error.ToHResult());
}

HRESULT ComFabricTransportOpenAsyncOperation::ComAsyncOperationContextEnd()
{
    return ComAsyncOperationContext::End();
}

HRESULT Api::BeginTransportOpen(
    IServiceCommunicationClientPtr & client,
    DWORD timeout, IFabricAsyncOperationCallback * callback, ComponentRootSPtr const & root,
    IFabricAsyncOperationContext ** context)
{
    auto operation = make_com<ComFabricTransportOpenAsyncOperation>(client);
    auto hr = operation->Initialize(timeout, callback, root);
    if (FAILED(hr)) { return hr; }
    return ComAsyncOperationContext::StartAndDetach(move(operation), context);
}

HRESULT Api::EndTransportOpen(IFabricAsyncOperationContext * context)
{
    return ComFabricTransportOpenAsyncOperation::End(context);
}
