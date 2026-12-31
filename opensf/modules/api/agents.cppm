// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <climits>
#include "Common/AsyncOperation.h"
#include "Common/ComBaseImports.h"
#include "Common/ComponentRoot.h"
#include "Common/StringUtility.h"
#include "Common/TimeSpan.h"
#include "api/definitions/InterfacePointers.h"

export module opensf.api.agents;
import std;

import opensf.fabriccontaineractivatorservice.internal;
import opensf.fabricfaultanalysisservice.internal;
import opensf.fabricgatewayresourcemanager.internal;
import opensf.fabricinfrastructureservice.internal;
import opensf.fabrictokenvalidationservice.internal;
import opensf.fabricupgradeorchestrationservice.internal;

export using ::IFabricContainerActivatorService;
export using ::IFabricContainerActivatorService2;
export using ::IFabricContainerActivatorServiceAgent;
export using ::IFabricContainerActivatorServiceAgent2;
export using ::IFabricFaultAnalysisServiceAgent;
export using ::IFabricGatewayResourceManagerAgent;
export using ::IFabricInfrastructureServiceAgent;
export using ::IFabricTokenValidationServiceAgent;
export using ::IFabricUpgradeOrchestrationServiceAgent;
export using ::IID_IFabricContainerActivatorServiceAgent;
export using ::IID_IFabricContainerActivatorServiceAgent2;
export using ::IID_IFabricFaultAnalysisServiceAgent;
export using ::IID_IFabricGatewayResourceManagerAgent;
export using ::IID_IFabricInfrastructureServiceAgent;
export using ::IID_IFabricTokenValidationServiceAgent;

using ::IFabricAsyncOperationCallback;
using ::IFabricAsyncOperationContext;
using ::IFabricContainerApiExecutionResult;
using ::IFabricFaultAnalysisService;
using ::IFabricGatewayResourceManager;
using ::IFabricInfrastructureService;
using ::IFabricInfrastructureTaskQueryResult;
using ::IFabricTokenValidationService;
using ::IFabricUpgradeOrchestrationService;
using ::IID_IFabricAsyncOperationContext;
using ::IID_IFabricInfrastructureTaskQueryResult;
using ::IID_IFabricUpgradeOrchestrationServiceAgent;

namespace Common
{
    using ::Common::ComAsyncOperationContext;
    using ::Common::ComStringResult;
}

export namespace Api
{
    Common::ComPointer<IFabricFaultAnalysisServiceAgent> CreateAgent(IFaultAnalysisServiceAgentPtr const & impl);
    Common::ComPointer<IFabricGatewayResourceManagerAgent> CreateAgent(IGatewayResourceManagerAgentPtr const & impl);
    Common::ComPointer<IFabricInfrastructureServiceAgent> CreateAgent(IInfrastructureServiceAgentPtr const & impl);
    Common::ComPointer<IFabricTokenValidationServiceAgent> CreateAgent(ITokenValidationServiceAgentPtr const & impl);
    Common::ComPointer<IFabricUpgradeOrchestrationServiceAgent> CreateAgent(IUpgradeOrchestrationServiceAgentPtr const & impl);
    IContainerActivatorServicePtr CreateServiceProxy(IFabricContainerActivatorService2 * service);
}

namespace Api
{
    IFaultAnalysisServicePtr CreateServiceProxy(IFabricFaultAnalysisService * service);
    IGatewayResourceManagerPtr CreateServiceProxy(IFabricGatewayResourceManager * service);
    IInfrastructureServicePtr CreateServiceProxy(IFabricInfrastructureService * service);
    ITokenValidationServicePtr CreateServiceProxy(IFabricTokenValidationService * service);
    IUpgradeOrchestrationServicePtr CreateServiceProxy(IFabricUpgradeOrchestrationService * service);
}

namespace Api
{
    template<class TComInterface>
    class ComProxySystemServiceBase : public Common::ComponentRoot
    {
        DENY_COPY(ComProxySystemServiceBase<TComInterface>);

    protected:
        ComProxySystemServiceBase(Common::ComPointer<TComInterface> const & comImpl);

        virtual ~ComProxySystemServiceBase();

        // SystemServiceCall
        Common::AsyncOperationSPtr BeginCallSystemServiceInternal(
            std::wstring const & action,
            std::wstring const & inputBlob,
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);
        Common::ErrorCode EndCallSystemServiceInternal(
            Common::AsyncOperationSPtr const & asyncOperation,
            /* [in][out] */ std::wstring & outputBlob);

    private:
        class CallSystemServiceOperation;

    protected:
        Common::ComPointer<TComInterface> const comImpl_;
    };
}

using namespace Common;

// ********************************************************************************************************************
// ComProxyAsyncOperation Classes
// ********************************************************************************************************************

//SystemServiceOperation
template<class TComInterface>
class Api::ComProxySystemServiceBase<TComInterface>::CallSystemServiceOperation : public Common::ComProxyAsyncOperation
{
    DENY_COPY(CallSystemServiceOperation)

public:
    CallSystemServiceOperation(
        /* [in] */ TComInterface & comImpl,
        /* [in] */ LPCWSTR action,
        /* [in] */ LPCWSTR inputBlob,
        TimeSpan const & timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
        : ComProxyAsyncOperation(callback, parent)
        , comImpl_(comImpl)
        , action_(action)
        , inputBlob_(inputBlob)
        , timeout_(timeout)
    {
    }

    virtual ~CallSystemServiceOperation() { }

    static ErrorCode End(AsyncOperationSPtr const & operation, IFabricStringResult ** reply)
    {
        auto casted = AsyncOperation::End<CallSystemServiceOperation>(operation);

        if (casted->get_Error().IsSuccess())
        {
            *reply = std::move(casted->result_);
        }

        return casted->get_Error();
    }

protected:

    DWORD GetDWORDTimeout() { return static_cast<DWORD>(timeout_.TotalMilliseconds()); }

    HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context)
    {
        return comImpl_.BeginCallSystemService(
            action_,
            inputBlob_,
            this->GetDWORDTimeout(),
            callback,
            context);
    }

    HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context)
    {
        return comImpl_.EndCallSystemService(context, (IFabricStringResult**)&result_);
    }

    TComInterface & comImpl_;
    LPCWSTR inputBlob_;
    LPCWSTR action_;
    IFabricStringResult * result_;
    TimeSpan const timeout_;
};

// ********************************************************************************************************************
// ComProxySystemServiceBase Implementation
//

template<class TComInterface>
Api::ComProxySystemServiceBase<TComInterface>::ComProxySystemServiceBase(
    ComPointer<TComInterface> const & comImpl)
    : comImpl_(comImpl)
{
}

template<class TComInterface>
Api::ComProxySystemServiceBase<TComInterface>::~ComProxySystemServiceBase()
{
}

// SystemServiceCall
template<class TComInterface>
AsyncOperationSPtr Api::ComProxySystemServiceBase<TComInterface>::BeginCallSystemServiceInternal(
    std::wstring const & action,
    std::wstring const & inputBlob,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<CallSystemServiceOperation>(
        *comImpl_.GetRawPointer(),
        action.c_str(),
        inputBlob.c_str(),
        timeout,
        callback,
        parent);
}

template<class TComInterface>
ErrorCode Api::ComProxySystemServiceBase<TComInterface>::EndCallSystemServiceInternal(
    AsyncOperationSPtr const & asyncOperation,
    /* [in][out] */ std::wstring & outputBlob)
{
    ComPointer<IFabricStringResult> publicOutput;
    ErrorCode result = CallSystemServiceOperation::End(asyncOperation, publicOutput.InitializationAddress());

    if (result.IsSuccess())
    {
        result = StringUtility::LpcwstrToWstring2(
            publicOutput->get_String(),
            true,
            0,
            INT_MAX,
            outputBlob
        );
    }

    return result;
}
