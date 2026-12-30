// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComBaseImports.h"
import opensf.fabriccommon;
#include <stddef.h>
#include "Common/AsyncOperationFwd.h"
#include "Common/ComponentRoot.h"
#include "Common/Threadpool.h"
#include "Common/TimeSpan.h"

namespace Common
{
    HRESULT ComCompletedAsyncOperationContext::End(/* [in] */ IFabricAsyncOperationContext * context)
    {
        if (context == NULL) { return E_POINTER; }

        ComPointer<ComCompletedAsyncOperationContext> thisOperation(context, opensf::abi::CompletedAsyncContextId);
        HRESULT hr = thisOperation->ComAsyncOperationContext::End();;
        if (FAILED(hr)) { return hr; }

        return thisOperation->Result;
    }

    HRESULT STDMETHODCALLTYPE ComCompletedAsyncOperationContext::Initialize(
        /* [in] */ ComponentRootSPtr const & rootSPtr,
        /* [in][optional] */ IFabricAsyncOperationCallback * callback)
    {
        return Initialize(S_OK, rootSPtr, callback);
    }

    HRESULT STDMETHODCALLTYPE ComCompletedAsyncOperationContext::Initialize(
        /* [in] */ HRESULT completionResult,
        /* [in] */ ComponentRootSPtr const & rootSPtr,
        /* [in][optional] */ IFabricAsyncOperationCallback * callback)
    {
        return Initialize(completionResult, TimeSpan::Zero, rootSPtr, callback);
    }

    
    HRESULT STDMETHODCALLTYPE ComCompletedAsyncOperationContext::Initialize(
        /* [in] */ HRESULT completionResult,
        /* [in] */ TimeSpan delayTime,
        /* [in] */ ComponentRootSPtr const & rootSPtr,
        /* [in][optional] */ IFabricAsyncOperationCallback * callback)
    {
        completionResult_ = completionResult;
        delayTime_ = delayTime;
        HRESULT hr = this->ComAsyncOperationContext::Initialize(rootSPtr, callback);
        if (FAILED(hr)) { return hr; }
        return S_OK;
    }

    void ComCompletedAsyncOperationContext::OnStart(
        /* [in] */ Common::AsyncOperationSPtr const & proxySPtr)
    {
        if (delayTime_ == TimeSpan::Zero)
        {
            this->TryComplete(proxySPtr, completionResult_);
        }
        else
        {
            Threadpool::Post([this, proxySPtr]
            {
                this->TryComplete(proxySPtr, completionResult_);
            },
            delayTime_,
            false);
        }
    }
}
