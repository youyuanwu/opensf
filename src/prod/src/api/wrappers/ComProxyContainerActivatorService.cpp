// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <FabricContainerActivatorService_.h>
#include "Common/ComUnknownBase.h"
#include "api/definitions/InterfacePointers.h"
#include "Common/ComProxyAsyncOperation.h"
#include "Common/TimeSpan.h"
#include "ServiceModel/hosting2/HostingTypes.h"
#include "ServiceModel/PublicApiHelper.h"
#include "api/definitions/IContainerActivatorService.h"

module opensf.api.agents;

import std;
import opensf.api.proxies;
import opensf.common.tracing;

namespace Api
{
    class ComProxyContainerActivatorService :
        public Common::ComponentRoot,
        public IContainerActivatorService,
        public Common::TextTraceComponent<Common::TraceTaskCodes::Hosting>
    {
        DENY_COPY(ComProxyContainerActivatorService);

    public:
        ComProxyContainerActivatorService(
            Common::ComPointer<IFabricContainerActivatorService2> const & comImpl);

        virtual ~ComProxyContainerActivatorService();

        virtual Common::ErrorCode StartEventMonitoring(
            bool isContainerServiceManaged,
            uint64 sinceTime);

        virtual Common::AsyncOperationSPtr BeginActivateContainer(
            Hosting2::ContainerActivationArgs const & activationArgs,
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);

        virtual Common::ErrorCode EndActivateContainer(
            Common::AsyncOperationSPtr const & operation,
            __out std::wstring & containerId);

        virtual Common::AsyncOperationSPtr BeginDeactivateContainer(
            Hosting2::ContainerDeactivationArgs const & deactivationArgs,
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);

        virtual Common::ErrorCode EndDeactivateContainer(
            Common::AsyncOperationSPtr const & operation);

        virtual Common::AsyncOperationSPtr BeginDownloadImages(
            std::vector<Hosting2::ContainerImageDescription> const & images,
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);

        virtual Common::ErrorCode EndDownloadImages(
            Common::AsyncOperationSPtr const & operation);

        virtual Common::AsyncOperationSPtr BeginDeleteImages(
            std::vector<std::wstring> const & images,
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);

        virtual Common::ErrorCode EndDeleteImages(
            Common::AsyncOperationSPtr const & operation);

        virtual Common::AsyncOperationSPtr BeginInvokeContainerApi(
            Hosting2::ContainerApiExecutionArgs const & apiExecArgs,
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);

        virtual Common::ErrorCode EndInvokeContainerApi(
            Common::AsyncOperationSPtr const & operation,
            __out Hosting2::ContainerApiExecutionResponse & apiExecResp);

        virtual Common::AsyncOperationSPtr BeginContainerUpdateRoutes(
            Hosting2::ContainerUpdateRoutesRequest const & updateRoutesRequest,
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);

        virtual Common::ErrorCode EndContainerUpdateRoutes(
            Common::AsyncOperationSPtr const & operation);

    private:
        class OpenAsyncOperation;
        class CloseAsyncOperation;

        class ActivateContainerAsyncOperation;
        class DeactivateContainerAsyncOperation;
        class DownloadContainerImagesAsyncOperation;
        class DeleteContainerImagesAsyncOperation;
        class InvokeContainerApiAsyncOperation;
        class ContainerUpdateRoutesAsyncOperation;

        Common::ComPointer<IFabricContainerActivatorService2> const comImpl_;
    };
}

using namespace std;
using namespace Common;
using namespace Api;
using namespace ServiceModel;
using namespace Hosting2;

StringLiteral const TraceType("ComProxyContainerActivatorService");

class ComProxyContainerActivatorService::ActivateContainerAsyncOperation : public ComProxyAsyncOperation
{
    DENY_COPY(ActivateContainerAsyncOperation)

public:
    ActivateContainerAsyncOperation(
        IFabricContainerActivatorService2 & comImpl,
        ContainerActivationArgs const & activationArgs,
        TimeSpan const & timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
        : ComProxyAsyncOperation(callback, parent)
        , comImpl_(comImpl)
        , activationArgs_(activationArgs)
        , timeout_(timeout)
    {
    }

    virtual ~ActivateContainerAsyncOperation() { }

    static ErrorCode End(
        AsyncOperationSPtr const & operation,
        __out std::wstring & containerId)
    {
        auto thisPtr = AsyncOperation::End<ActivateContainerAsyncOperation>(operation);

        if (!(thisPtr->get_Error().IsSuccess()))
        {
            return thisPtr->get_Error();
        }
        
        auto fabricStr = thisPtr->result_->get_String();
        auto error = StringUtility::LpcwstrToWstring2(fabricStr, false, containerId);
        if (!error.IsSuccess())
        {
            WriteWarning(
                TraceType,
                "StringUtility::LpcwstrToWstring2: Failed to parse containerId: Error={0}.",
                error);
        }
        
        return error;
    }

protected:
    DWORD GetDWORDTimeout() { return static_cast<DWORD>(timeout_.TotalMilliseconds()); }

    HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context)
    {
        ScopedHeap heap;
        FABRIC_CONTAINER_ACTIVATION_ARGS fabricActivationArgs = {};

        auto error = activationArgs_.ToPublicApi(heap, fabricActivationArgs);
        if (!error.IsSuccess())
        {
            WriteWarning(
                TraceType,
                "activationArgs_.ToPublicApi() failed with Error={0}.",
                error);

            return error.ToHResult();
        }

        return comImpl_.BeginActivateContainer(
            &fabricActivationArgs,
            this->GetDWORDTimeout(),
            callback,
            context);
    }

    HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context)
    {
        return comImpl_.EndActivateContainer(context, &result_);
    }

private:
    IFabricContainerActivatorService2 & comImpl_;
    ContainerActivationArgs activationArgs_;
    TimeSpan timeout_;
    IFabricStringResult * result_;
};

class ComProxyContainerActivatorService::DeactivateContainerAsyncOperation : public ComProxyAsyncOperation
{
    DENY_COPY(DeactivateContainerAsyncOperation)

public:
    DeactivateContainerAsyncOperation(
        IFabricContainerActivatorService2 & comImpl,
        ContainerDeactivationArgs const & deactivationArgs,
        TimeSpan const & timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
        : ComProxyAsyncOperation(callback, parent)
        , comImpl_(comImpl)
        , deactivationArgs_(deactivationArgs)
        , timeout_(timeout)
    {
    }

    virtual ~DeactivateContainerAsyncOperation() { }

    static ErrorCode End(AsyncOperationSPtr const & operation)
    {
        auto thisPtr = AsyncOperation::End<DeactivateContainerAsyncOperation>(operation);
        return thisPtr->get_Error();
    }

protected:
    DWORD GetDWORDTimeout() { return static_cast<DWORD>(timeout_.TotalMilliseconds()); }

    HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context)
    {
        ScopedHeap heap;
        FABRIC_CONTAINER_DEACTIVATION_ARGS fabricDeactivationArgs = {};

        auto error = deactivationArgs_.ToPublicApi(heap, fabricDeactivationArgs);
        if (!error.IsSuccess())
        {
            WriteWarning(
                TraceType,
                "deactivationArgs_.ToPublicApi() failed with Error={0}.",
                error);

            return error.ToHResult();
        }

        return comImpl_.BeginDeactivateContainer(
            &fabricDeactivationArgs,
            this->GetDWORDTimeout(),
            callback,
            context);
    }

    HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context)
    {
        return comImpl_.EndDeactivateContainer(context);
    }

private:
    IFabricContainerActivatorService2 & comImpl_;
    ContainerDeactivationArgs deactivationArgs_;
    TimeSpan timeout_;
};

class ComProxyContainerActivatorService::InvokeContainerApiAsyncOperation : public ComProxyAsyncOperation
{
    DENY_COPY(InvokeContainerApiAsyncOperation)

public:
    InvokeContainerApiAsyncOperation(
        IFabricContainerActivatorService2 & comImpl,
        ContainerApiExecutionArgs const & apiExecArgs,
        TimeSpan const & timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
        : ComProxyAsyncOperation(callback, parent)
        , comImpl_(comImpl)
        , apiExecArgs_(apiExecArgs)
        , timeout_(timeout)
    {
    }

    virtual ~InvokeContainerApiAsyncOperation() { }

    static ErrorCode End(AsyncOperationSPtr const & operation, ContainerApiExecutionResponse & apiExecResp)
    {
        auto thisPtr = AsyncOperation::End<InvokeContainerApiAsyncOperation>(operation);

        if (!(thisPtr->get_Error().IsSuccess()))
        {
            return thisPtr->get_Error();
        }

        auto fabricResult = thisPtr->result->get_Result();
        auto error = apiExecResp.FromPublicApi(*fabricResult);
        if (!error.IsSuccess())
        {
            WriteWarning(
                TraceType,
                "apiExecResp.FromPublicApi() failed with Error={0}.",
                error);
        }

        return error;
    }

protected:
    DWORD GetDWORDTimeout() { return static_cast<DWORD>(timeout_.TotalMilliseconds()); }

    HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context)
    {
        ScopedHeap heap;
        FABRIC_CONTAINER_API_EXECUTION_ARGS execArgs = {};

        auto error = apiExecArgs_.ToPublicApi(heap, execArgs);
        if (!error.IsSuccess())
        {
            WriteWarning(
                TraceType,
                "apiExecArgs_.ToPublicApi() failed with Error={0}.",
                error);

            return error.ToHResult();
        }

        return comImpl_.BeginInvokeContainerApi(
            &execArgs,
            this->GetDWORDTimeout(),
            callback,
            context);
    }

    HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context)
    {
        return comImpl_.EndInvokeContainerApi(context, &result);
    }

private:
    IFabricContainerActivatorService2 & comImpl_;
    ContainerApiExecutionArgs apiExecArgs_;
    TimeSpan timeout_;
    IFabricContainerApiExecutionResult * result;
};

class ComProxyContainerActivatorService::DownloadContainerImagesAsyncOperation : public ComProxyAsyncOperation
{
    DENY_COPY(DownloadContainerImagesAsyncOperation)

public:
    DownloadContainerImagesAsyncOperation(
        IFabricContainerActivatorService2 & comImpl,
        vector<ContainerImageDescription> const& images,
        TimeSpan const & timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
        : ComProxyAsyncOperation(callback, parent)
        , comImpl_(comImpl)
        , images_(images)
        , timeout_(timeout)
    {
    }

    virtual ~DownloadContainerImagesAsyncOperation() { }

    static ErrorCode End(AsyncOperationSPtr const & operation)
    {
        auto thisPtr = AsyncOperation::End<DownloadContainerImagesAsyncOperation>(operation);
        return thisPtr->get_Error();
    }

protected:
    DWORD GetDWORDTimeout() { return static_cast<DWORD>(timeout_.TotalMilliseconds()); }

    HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context)
    {
        ScopedHeap heap;
        FABRIC_CONTAINER_IMAGE_DESCRIPTION_LIST fabricImageList = {};

        auto error = PublicApiHelper::ToPublicApiList<
            ContainerImageDescription, 
            FABRIC_CONTAINER_IMAGE_DESCRIPTION, 
            FABRIC_CONTAINER_IMAGE_DESCRIPTION_LIST>(heap, images_, fabricImageList);
        if (!error.IsSuccess())
        {
            WriteWarning(
                TraceType,
                "PublicApiHelper::ToPublicApiList() for contaier download failed with Error={0}.",
                error);

            return error.ToHResult();
        }

        return comImpl_.BeginDownloadImages(
            &fabricImageList,
            this->GetDWORDTimeout(),
            callback,
            context);
    }

    HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context)
    {
        return comImpl_.EndDownloadImages(context);
    }

private:
    IFabricContainerActivatorService2 & comImpl_;
    vector<ContainerImageDescription> images_;
    TimeSpan timeout_;
};

class ComProxyContainerActivatorService::DeleteContainerImagesAsyncOperation : public ComProxyAsyncOperation
{
    DENY_COPY(DeleteContainerImagesAsyncOperation)

public:
    DeleteContainerImagesAsyncOperation(
        IFabricContainerActivatorService2 & comImpl,
        vector<wstring> const& images,
        TimeSpan const & timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
        : ComProxyAsyncOperation(callback, parent)
        , comImpl_(comImpl)
        , images_(images)
        , timeout_(timeout)
    {
    }

    virtual ~DeleteContainerImagesAsyncOperation() { }

    static ErrorCode End(AsyncOperationSPtr const & operation)
    {
        auto thisPtr = AsyncOperation::End<DeleteContainerImagesAsyncOperation>(operation);
        return thisPtr->get_Error();
    }

protected:
    DWORD GetDWORDTimeout() { return static_cast<DWORD>(timeout_.TotalMilliseconds()); }

    HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context)
    {
        ScopedHeap heap;
        auto fabricImageList = heap.AddItem<FABRIC_STRING_LIST>();

        StringList::ToPublicAPI(heap, images_, fabricImageList);

        return comImpl_.BeginDeleteImages(
            fabricImageList.GetRawPointer(),
            this->GetDWORDTimeout(),
            callback,
            context);
    }

    HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context)
    {
        return comImpl_.EndDeleteImages(context);
    }

private:
    IFabricContainerActivatorService2 & comImpl_;
    vector<wstring> images_;
    TimeSpan timeout_;
};

class ComProxyContainerActivatorService::ContainerUpdateRoutesAsyncOperation : public ComProxyAsyncOperation
{
    DENY_COPY(ContainerUpdateRoutesAsyncOperation)

public:
    ContainerUpdateRoutesAsyncOperation(
        IFabricContainerActivatorService2 & comImpl,
        Hosting2::ContainerUpdateRoutesRequest const & updateRoutesRequest,
        TimeSpan const & timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
        : ComProxyAsyncOperation(callback, parent)
        , comImpl_(comImpl)
        , updateRoutesRequest_(move(updateRoutesRequest))
        , timeout_(timeout)
    {
    }

    virtual ~ContainerUpdateRoutesAsyncOperation() { }

    static ErrorCode End(AsyncOperationSPtr const & operation)
    {
        auto thisPtr = AsyncOperation::End<ContainerUpdateRoutesAsyncOperation>(operation);
        return thisPtr->get_Error();
    }

protected:
    DWORD GetDWORDTimeout() { return static_cast<DWORD>(timeout_.TotalMilliseconds()); }

    HRESULT BeginComAsyncOperation(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context)
    {
        ScopedHeap heap;
        FABRIC_CONTAINER_UPDATE_ROUTE_ARGS fabricUpdateRouteArgs = {};

        fabricUpdateRouteArgs.ContainerId = heap.AddString(this->updateRoutesRequest_.ContainerId);
        fabricUpdateRouteArgs.ContainerName = heap.AddString(this->updateRoutesRequest_.ContainerName);
        fabricUpdateRouteArgs.ApplicationId = heap.AddString(this->updateRoutesRequest_.ApplicationId);
        fabricUpdateRouteArgs.ApplicationName = heap.AddString(this->updateRoutesRequest_.ApplicationName);
        fabricUpdateRouteArgs.NetworkType = NetworkType::ToPublicApi(this->updateRoutesRequest_.NetworkType);
        fabricUpdateRouteArgs.AutoRemove = this->updateRoutesRequest_.AutoRemove;
        fabricUpdateRouteArgs.IsContainerRoot = this->updateRoutesRequest_.IsContainerRoot;
        fabricUpdateRouteArgs.CgroupName = heap.AddString(this->updateRoutesRequest_.CgroupName);

        auto gatewayIpAddresses = heap.AddItem<FABRIC_STRING_LIST>();
        StringList::ToPublicAPI(heap, this->updateRoutesRequest_.GatewayIpAddresses, gatewayIpAddresses);
        fabricUpdateRouteArgs.GatewayIpAddresses = gatewayIpAddresses.GetRawPointer();

        return comImpl_.BeginContainerUpdateRoutes(
            &fabricUpdateRouteArgs,
            this->GetDWORDTimeout(),
            callback,
            context);
    }

    HRESULT EndComAsyncOperation(IFabricAsyncOperationContext * context)
    {
        return comImpl_.EndContainerUpdateRoutes(context);
    }

private:
    IFabricContainerActivatorService2 & comImpl_;
    ContainerUpdateRoutesRequest updateRoutesRequest_;
    TimeSpan timeout_;
};

ComProxyContainerActivatorService::ComProxyContainerActivatorService(
    ComPointer<IFabricContainerActivatorService2> const & comImpl)
    : IContainerActivatorService()
    , comImpl_(comImpl)
{
}

ComProxyContainerActivatorService::~ComProxyContainerActivatorService()
{
}

ErrorCode ComProxyContainerActivatorService::StartEventMonitoring(
    bool isContainerServiceManaged,
    uint64 sinceTime)
{
    auto hr = comImpl_->StartEventMonitoring(isContainerServiceManaged, sinceTime);

    return ErrorCode::FromHResult(hr, true);
}

AsyncOperationSPtr ComProxyContainerActivatorService::BeginActivateContainer(
    ContainerActivationArgs const & activationArgs,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    auto operation = AsyncOperation::CreateAndStart<ActivateContainerAsyncOperation>(
        *comImpl_.GetRawPointer(),
        activationArgs,
        timeout,
        callback,
        parent);

    return operation;
}

ErrorCode ComProxyContainerActivatorService::EndActivateContainer(
    AsyncOperationSPtr const & operation,
    __out std::wstring & containerId)
{
    return ActivateContainerAsyncOperation::End(operation, containerId);
}

AsyncOperationSPtr ComProxyContainerActivatorService::BeginDeactivateContainer(
    ContainerDeactivationArgs const & deactivationArgs,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    auto operation = AsyncOperation::CreateAndStart<DeactivateContainerAsyncOperation>(
        *comImpl_.GetRawPointer(),
        deactivationArgs,
        timeout,
        callback,
        parent);

    return operation;
}

ErrorCode ComProxyContainerActivatorService::EndDeactivateContainer(
    AsyncOperationSPtr const & operation)
{
    return DeactivateContainerAsyncOperation::End(operation);
}

AsyncOperationSPtr ComProxyContainerActivatorService::BeginDownloadImages(
    vector<ContainerImageDescription> const & images,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    auto operation = AsyncOperation::CreateAndStart<DownloadContainerImagesAsyncOperation>(
        *comImpl_.GetRawPointer(),
        images,
        timeout,
        callback,
        parent);

    return operation;
}

ErrorCode ComProxyContainerActivatorService::EndDownloadImages(
    AsyncOperationSPtr const & operation)
{
    return DownloadContainerImagesAsyncOperation::End(operation);
}

AsyncOperationSPtr ComProxyContainerActivatorService::BeginDeleteImages(
    vector<wstring> const & images,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    auto operation = AsyncOperation::CreateAndStart<DeleteContainerImagesAsyncOperation>(
        *comImpl_.GetRawPointer(),
        images,
        timeout,
        callback,
        parent);

    return operation;
}

ErrorCode ComProxyContainerActivatorService::EndDeleteImages(
    AsyncOperationSPtr const & operation)
{
    return DeleteContainerImagesAsyncOperation::End(operation);
}

AsyncOperationSPtr ComProxyContainerActivatorService::BeginInvokeContainerApi(
    ContainerApiExecutionArgs const & apiExecArgs,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    auto operation = AsyncOperation::CreateAndStart<InvokeContainerApiAsyncOperation>(
        *comImpl_.GetRawPointer(),
        apiExecArgs,
        timeout,
        callback,
        parent);

    return operation;
}

ErrorCode ComProxyContainerActivatorService::EndInvokeContainerApi(
    AsyncOperationSPtr const & operation,
    __out ContainerApiExecutionResponse & apiExecResp)
{
    return InvokeContainerApiAsyncOperation::End(operation, apiExecResp);
}

AsyncOperationSPtr ComProxyContainerActivatorService::BeginContainerUpdateRoutes(
    ContainerUpdateRoutesRequest const & updateRoutesRequest,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    auto operation = AsyncOperation::CreateAndStart<ContainerUpdateRoutesAsyncOperation>(
        *comImpl_.GetRawPointer(),
        updateRoutesRequest,
        timeout,
        callback,
        parent);

    return operation;
}

ErrorCode ComProxyContainerActivatorService::EndContainerUpdateRoutes(
    Common::AsyncOperationSPtr const & operation)
{
    return ContainerUpdateRoutesAsyncOperation::End(operation);
}

Api::IContainerActivatorServicePtr Api::CreateServiceProxy(IFabricContainerActivatorService2 * service)
{
    return CreateRootedProxy<IContainerActivatorService, ComProxyContainerActivatorService>(service);
}
