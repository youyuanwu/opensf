// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TimeSpan.h"
#include "Common/AsyncOperation.h"
#include "Common/ComponentRoot.h"
#include "Common/EnvironmentMap.h"
#include "Common/Guid.h"
#include "Common/Win32Types.h"

import std;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.hosting.com;
import opensf.hosting.hosts;

using namespace Common;
using namespace ServiceModel;
using namespace Hosting2;

// {D067B0C9-0710-4A37-A28C-D5A974036771}
static const GUID CLSID_ActivateCodePackageComAsyncOperationContext =
{ 0xd067b0c9, 0x710, 0x4a37,{ 0xa2, 0x8c, 0xd5, 0xa9, 0x74, 0x3, 0x67, 0x71 } };

class ComApplicationHostCodePackageActivator::ActivateCodePackageComAsyncOperationContext
    : public HostComAsyncOperationContext<
        ComApplicationHostCodePackageActivator::ActivateCodePackageComAsyncOperationContext,
        CLSID_ActivateCodePackageComAsyncOperationContext>
{
    DENY_COPY(ActivateCodePackageComAsyncOperationContext)

public:
    explicit ActivateCodePackageComAsyncOperationContext(/* [in] */ ComApplicationHostCodePackageActivator & owner)
        : HostComAsyncOperationContext()
        , owner_(owner)
        , codePackageNames_()
        , timeout_()
    {
    }

    virtual ~ActivateCodePackageComAsyncOperationContext()
    {
    }

    SfResult Initialize(
        /* [in] */ ComponentRootSPtr const & rootSPtr,
        /* [in] */ FABRIC_STRING_LIST *codePackageNames,
        /* [in] */ FABRIC_STRING_MAP *environment,
        /* [in] */ std::uint32_t timeoutMilliseconds,
        /* [in] */ IFabricAsyncOperationCallback * callback)
    {
        auto hr = this->ComAsyncOperationContext::Initialize(rootSPtr, callback);
        if (hr < 0)
        { 
            return hr; 
        }

        if (codePackageNames == nullptr)
        { 
            return HResultValues::InvalidArgument;
        }
        
        auto error = StringList::FromPublicApi(*codePackageNames, codePackageNames_);
        if (!error.IsSuccess())
        {
            return error.ToHResult();
        }

        if (environment != nullptr)
        {
            error = PublicApiHelper::FromPublicApiStringMap(*environment, environment_);
            if (!error.IsSuccess())
            {
                return error.ToHResult();
            }
        }

        timeout_ = owner_.GetTimeSpan(timeoutMilliseconds);

        return HResultValues::Success;
    }

    static SfResult End(/* [in] */ IFabricAsyncOperationContext * context)
    {
        if (context == NULL) { return HResultValues::ArgumentNull; }

        auto thisOperation = ActivateCodePackageComAsyncOperationContext::FromContext(context);
        
        return thisOperation->Result;
    }

protected:
    void OnStart(/* [in] */ AsyncOperationSPtr const & proxySPtr)
    {
        auto operation = owner_.activatorImpl_->BeginActivateCodePackage(
            codePackageNames_,
            std::move(environment_),
            timeout_,
            [this](AsyncOperationSPtr const & operation) 
            { 
                this->FinishActivateCodePackage(operation, false);
            },
            proxySPtr);

        this->FinishActivateCodePackage(operation, true);
    }

private:

    void FinishActivateCodePackage(AsyncOperationSPtr const & operation, bool expectCompletedSynchronously)
    {
        if (operation->CompletedSynchronously != expectCompletedSynchronously)
        {
            return;
        }

        auto error = owner_.activatorImpl_->EndActivateCodePackage(operation);
        
        this->TryComplete(operation->Parent, error.ToHResult());
    }

private:
    ComApplicationHostCodePackageActivator & owner_;
    TimeSpan timeout_;
    std::vector<std::wstring> codePackageNames_;
    EnvironmentMap environment_;
};

// {DF27D9A9-24FE-4B9B-B9A1-856AF7DFC178}
static const GUID CLSID_DeactivateCodePackageComAsyncOperationContext =
{ 0xdf27d9a9, 0x24fe, 0x4b9b,{ 0xb9, 0xa1, 0x85, 0x6a, 0xf7, 0xdf, 0xc1, 0x78 } };

class ComApplicationHostCodePackageActivator::DeactivateCodePackageComAsyncOperationContext
    : public HostComAsyncOperationContext<
        ComApplicationHostCodePackageActivator::DeactivateCodePackageComAsyncOperationContext,
        CLSID_DeactivateCodePackageComAsyncOperationContext>
{
    DENY_COPY(DeactivateCodePackageComAsyncOperationContext)

public:
    explicit DeactivateCodePackageComAsyncOperationContext(/* [in] */ ComApplicationHostCodePackageActivator & owner)
        : HostComAsyncOperationContext()
        , owner_(owner)
        , codePackageNames_()
        , timeout_()
    {
    }

    virtual ~DeactivateCodePackageComAsyncOperationContext()
    {
    }

    SfResult Initialize(
        /* [in] */ ComponentRootSPtr const & rootSPtr,
        /* [in] */ FABRIC_STRING_LIST *codePackageNames,
        /* [in] */ std::uint32_t timeoutMilliseconds,
        /* [in] */ IFabricAsyncOperationCallback * callback)
    {
        auto hr = this->ComAsyncOperationContext::Initialize(rootSPtr, callback);
        if (hr < 0)
        {
            return hr;
        }

        if (codePackageNames == nullptr)
        {
            return HResultValues::InvalidArgument;
        }

        auto error = StringList::FromPublicApi(*codePackageNames, codePackageNames_);
        if (!error.IsSuccess())
        {
            return error.ToHResult();
        }

        timeout_ = owner_.GetTimeSpan(timeoutMilliseconds);

        return HResultValues::Success;
    }

    static SfResult End(/* [in] */ IFabricAsyncOperationContext * context)
    {
        if (context == NULL) { return HResultValues::ArgumentNull; }

        auto thisOperation = DeactivateCodePackageComAsyncOperationContext::FromContext(context);

        return thisOperation->Result;
    }

protected:
    void OnStart(/* [in] */ AsyncOperationSPtr const & proxySPtr)
    {
        auto operation = owner_.activatorImpl_->BeginDeactivateCodePackage(
            codePackageNames_,
            timeout_,
            [this](AsyncOperationSPtr const & operation)
            {
                this->FinishDeactivateCodePackage(operation, false);
            },
            proxySPtr);

        this->FinishDeactivateCodePackage(operation, true);
    }

private:

    void FinishDeactivateCodePackage(AsyncOperationSPtr const & operation, bool expectCompletedSynchronously)
    {
        if (operation->CompletedSynchronously != expectCompletedSynchronously)
        {
            return;
        }

        auto error = owner_.activatorImpl_->EndDeactivateCodePackage(operation);

        this->TryComplete(operation->Parent, error.ToHResult());
    }

private:
    ComApplicationHostCodePackageActivator & owner_;
    TimeSpan timeout_;
    std::vector<std::wstring> codePackageNames_;
};

ComApplicationHostCodePackageActivator::ComApplicationHostCodePackageActivator(
    ApplicationHostCodePackageActivatorSPtr const & activatorImpl)
    : ITentativeApplicationHostCodePackageActivator()
    , ComUnknownBase()
    , objectId_(Guid::NewGuid().ToString())
    , activatorImpl_(activatorImpl)
{
    activatorImpl_->RegisterComCodePackageActivator(objectId_, *this);
}

ComApplicationHostCodePackageActivator::~ComApplicationHostCodePackageActivator()
{
    activatorImpl_->UnregisterComCodePackageActivator(objectId_);
}

Win32ULong  ComApplicationHostCodePackageActivator::TryAddRef()
{
    return this->BaseTryAddRef();
}

SfResult ComApplicationHostCodePackageActivator::BeginActivateCodePackage(
    /* [in] */ FABRIC_STRING_LIST *codePackageNames,
    /* [in] */ FABRIC_STRING_MAP *environment,
    /* [in] */ std::uint32_t timeoutMilliseconds,
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    ComPointer<IUnknown> rootCPtr;
    auto hr = this->QueryInterface(IID_IUnknown, (void**)rootCPtr.InitializationAddress());
    if (hr < 0) { return ComUtility::OnPublicApiReturn(hr); }

    auto root = std::make_shared<ComComponentRoot<IUnknown>>(std::move(rootCPtr));

    auto operation = make_com<ActivateCodePackageComAsyncOperationContext>(*this);
    hr = operation->Initialize(
        root,
        codePackageNames,
        environment,
        timeoutMilliseconds,
        callback);
    if (hr < 0)
    { 
        return ComUtility::OnPublicApiReturn(hr); 
    }

    return ComUtility::OnPublicApiReturn(
        ComAsyncOperationContext::StartAndDetach(std::move(operation), context));
}

SfResult ComApplicationHostCodePackageActivator::EndActivateCodePackage(
    /* [in] */ IFabricAsyncOperationContext *context)
{
    return ComUtility::OnPublicApiReturn(
        ActivateCodePackageComAsyncOperationContext::End(context));
}

SfResult ComApplicationHostCodePackageActivator::BeginDeactivateCodePackage(
    /* [in] */ FABRIC_STRING_LIST *codePackageNames,
    /* [in] */ std::uint32_t timeoutMilliseconds,
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    ComPointer<IUnknown> rootCPtr;
    auto hr = this->QueryInterface(IID_IUnknown, (void**)rootCPtr.InitializationAddress());
    if (hr < 0) { return ComUtility::OnPublicApiReturn(hr); }

    auto root = std::make_shared<ComComponentRoot<IUnknown>>(std::move(rootCPtr));

    auto operation = make_com<DeactivateCodePackageComAsyncOperationContext>(*this);
    hr = operation->Initialize(
        root,
        codePackageNames,
        timeoutMilliseconds,
        callback);
    if (hr < 0)
    {
        return ComUtility::OnPublicApiReturn(hr);
    }

    return ComUtility::OnPublicApiReturn(
        ComAsyncOperationContext::StartAndDetach(std::move(operation), context));
}

SfResult ComApplicationHostCodePackageActivator::EndDeactivateCodePackage(
    /* [in] */ IFabricAsyncOperationContext *context)
{
    return ComUtility::OnPublicApiReturn(
        DeactivateCodePackageComAsyncOperationContext::End(context));
}

SfResult ComApplicationHostCodePackageActivator::AbortCodePackage(
    /* [in] */ FABRIC_STRING_LIST *codePackageNames)
{
    if (codePackageNames == nullptr || codePackageNames->Count == 0)
    {
        return HResultValues::InvalidArgument;
    }

    std::vector<std::wstring> codePackageNameList;
    auto error = StringList::FromPublicApi(*codePackageNames, codePackageNameList);
    if (!error.IsSuccess())
    {
        return error.ToHResult();
    }

    activatorImpl_->AbortCodePackage(codePackageNameList);

    return HResultValues::Success;
}

SfResult ComApplicationHostCodePackageActivator::RegisterCodePackageEventHandler(
    /* [in] */ IFabricCodePackageEventHandler *eventHandler,
    /* [retval][out] */ std::uint64_t *callbackHandle)
{
    if (eventHandler == NULL || callbackHandle == NULL)
    { 
        return ComUtility::OnPublicApiReturn(HResultValues::ArgumentNull);
    }

    ComPointer<IFabricCodePackageEventHandler> handlerCPtr;
    handlerCPtr.SetAndAddRef(eventHandler);

    auto handleId = activatorImpl_->RegisterCodePackageEventHandler(
        handlerCPtr,
        objectId_);

    *callbackHandle = handleId;

    return HResultValues::Success;
}

SfResult ComApplicationHostCodePackageActivator::UnregisterCodePackageEventHandler(
    /* [in] */ std::uint64_t callbackHandle)
{
    activatorImpl_->UnregisterCodePackageEventHandler(callbackHandle);

    return HResultValues::Success;
}

TimeSpan ComApplicationHostCodePackageActivator::GetTimeSpan(std::uint32_t timeMilliSec)
{
    if (timeMilliSec == InfiniteComTimeout)
    {
        return TimeSpan::MaxValue;
    }

    if (timeMilliSec == 0)
    {
        return HostingConfig::GetConfig().ActivationTimeout;
    }
    
    return TimeSpan::FromMilliseconds(static_cast<double>(timeMilliSec));
}

