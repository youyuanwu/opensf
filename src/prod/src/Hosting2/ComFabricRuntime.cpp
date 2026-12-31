// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TimeoutHelper.h"
#include "Common/AsyncOperation.h"
#include "Common/ComponentRoot.h"
#include "Common/ParameterValidator.h"
#include "Common/Win32Types.h"

import std;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.hosting.com;
import opensf.hosting.hosts;

using namespace Common;
using namespace Hosting2;

// ********************************************************************************************************************
// ComFabricRuntime::RegisterStatelessServiceFactoryComAsyncOperationContext Implementation
//

// {1674361B-4A80-43AA-9292-13003AB01B34}
static const GUID CLSID_RegisterStatelessServiceFactoryComAsyncOperationContext =
{ 0x1674361b, 0x4a80, 0x43aa, { 0x92, 0x92, 0x13, 0x0, 0x3a, 0xb0, 0x1b, 0x34 } };

class ComFabricRuntime::RegisterStatelessServiceFactoryComAsyncOperationContext
    : public HostComAsyncOperationContext<
        ComFabricRuntime::RegisterStatelessServiceFactoryComAsyncOperationContext,
        CLSID_RegisterStatelessServiceFactoryComAsyncOperationContext>
{
      DENY_COPY(RegisterStatelessServiceFactoryComAsyncOperationContext)

public:
    explicit RegisterStatelessServiceFactoryComAsyncOperationContext(/* [in] */ ComFabricRuntime & owner)
        : HostComAsyncOperationContext(),
        owner_(owner),
        serviceType_(),
        factory_(),
        timeout_()
    {
    }

    virtual ~RegisterStatelessServiceFactoryComAsyncOperationContext()
    {
    }

    SfResult Initialize(
        /* [in] */ ComponentRootSPtr const & rootSPtr,
        /* [in] */ wchar_t const * serviceType,
        /* [in] */ IFabricStatelessServiceFactory *factory,
        /* [in] */ std::uint32_t timeoutMilliseconds,
        /* [in] */ IFabricAsyncOperationCallback * callback)
    {
        SfResult hr = this->ComAsyncOperationContext::Initialize(rootSPtr, callback);
        if (hr < 0) { return hr; }

        if (serviceType == NULL || factory == NULL) { return HResultValues::ArgumentNull; }
        if (!ParameterValidator::IsValid(serviceType).IsSuccess()) { return HResultValues::InvalidArgument; }

        serviceType_ = std::wstring(serviceType);
        factory_.SetAndAddRef(factory);
    
        if (timeoutMilliseconds == InfiniteComTimeout)
        {
            timeout_ = TimeSpan::MaxValue;
        }
        else if (timeoutMilliseconds == 0)
        {
            timeout_ = HostingConfig::GetConfig().ServiceFactoryRegistrationTimeout;
        }
        else
        {
            timeout_ = TimeSpan::FromMilliseconds(static_cast<double>(timeoutMilliseconds));
        }

        return HResultValues::Success;
    }

    static SfResult End(/* [in] */ IFabricAsyncOperationContext * context)
    {
        if (context == NULL) { return HResultValues::ArgumentNull; }

        auto thisOperation = RegisterStatelessServiceFactoryComAsyncOperationContext::FromContext(context);
        return thisOperation->Result;
    }

protected:
    void OnStart(/* [in] */ AsyncOperationSPtr const & proxySPtr)
    {
        auto operation = owner_.Runtime->FactoryManager->BeginRegisterStatelessServiceFactory(
            serviceType_,
            factory_,
            timeout_,
            [this](AsyncOperationSPtr const & operation){ this->FinishRegisterStatelessServiceFactory(operation, false); },
            proxySPtr);
        FinishRegisterStatelessServiceFactory(operation, true);
    }

private:
    void FinishRegisterStatelessServiceFactory(AsyncOperationSPtr const & operation, bool expectCompletedSynchronously)
    {
        if (operation->CompletedSynchronously != expectCompletedSynchronously)
        {
            return;
        }

        auto error = owner_.Runtime->FactoryManager->EndRegisterStatelessServiceFactory(operation);
        TryComplete(operation->Parent, error.ToHResult());
    }

private:
    ComFabricRuntime & owner_;
    TimeSpan timeout_;
    std::wstring serviceType_;
    ComPointer<IFabricStatelessServiceFactory> factory_;
};

// ********************************************************************************************************************
// ComFabricRuntime::RegisterStatefulServiceFactoryComAsyncOperationContext Implementation
//

// {727A535F-A361-4626-84CA-4FDBEB9BC0D4}
static const GUID CLSID_RegisterStatefulServiceFactoryComAsyncOperationContext =
{ 0x727a535f, 0xa361, 0x4626, { 0x84, 0xca, 0x4f, 0xdb, 0xeb, 0x9b, 0xc0, 0xd4 } };

class ComFabricRuntime::RegisterStatefulServiceFactoryComAsyncOperationContext
    : public HostComAsyncOperationContext<
        ComFabricRuntime::RegisterStatefulServiceFactoryComAsyncOperationContext,
        CLSID_RegisterStatefulServiceFactoryComAsyncOperationContext>
{
      DENY_COPY(RegisterStatefulServiceFactoryComAsyncOperationContext)

public:
    explicit RegisterStatefulServiceFactoryComAsyncOperationContext(/* [in] */ ComFabricRuntime & owner)
        : HostComAsyncOperationContext(),
        owner_(owner),
        serviceType_(),
        factory_(),
        timeout_()
    {
    }

    virtual ~RegisterStatefulServiceFactoryComAsyncOperationContext()
    {
    }

    SfResult Initialize(
        /* [in] */ ComponentRootSPtr const & rootSPtr,
        /* [in] */ wchar_t const * serviceType,
        /* [in] */ IFabricStatefulServiceFactory *factory,
        /* [in] */ std::uint32_t timeoutMilliseconds,
        /* [in] */ IFabricAsyncOperationCallback * callback)
    {
        SfResult hr = this->ComAsyncOperationContext::Initialize(rootSPtr, callback);
        if (hr < 0) { return hr; }
        
        if (serviceType == NULL || factory == NULL) { return HResultValues::ArgumentNull; }
        if (!ParameterValidator::IsValid(serviceType).IsSuccess()) { return HResultValues::InvalidArgument; }

        serviceType_ = std::wstring(serviceType);
        factory_.SetAndAddRef(factory);
    
        if (timeoutMilliseconds == InfiniteComTimeout)
        {
            timeout_ = TimeSpan::MaxValue;
        }
        else if (timeoutMilliseconds == 0)
        {
            timeout_ = HostingConfig::GetConfig().ServiceFactoryRegistrationTimeout;
        }
        else
        {
            timeout_ = TimeSpan::FromMilliseconds(static_cast<double>(timeoutMilliseconds));
        }

        return HResultValues::Success;
    }

    static SfResult End(/* [in] */ IFabricAsyncOperationContext * context)
    {
        if (context == NULL) { return HResultValues::ArgumentNull; }

        auto thisOperation = RegisterStatefulServiceFactoryComAsyncOperationContext::FromContext(context);
        return thisOperation->Result;
    }

protected:
    void OnStart(/* [in] */ AsyncOperationSPtr const & proxySPtr)
    {
        auto operation = owner_.Runtime->FactoryManager->BeginRegisterStatefulServiceFactory(
            serviceType_,
            factory_,
            timeout_,
            [this](AsyncOperationSPtr const & operation){ this->FinishRegisterStatefulServiceFactory(operation, false); },
            proxySPtr);
        FinishRegisterStatefulServiceFactory(operation, true);
    }

private:
    void FinishRegisterStatefulServiceFactory(AsyncOperationSPtr const & operation, bool expectCompletedSynchronously)
    {
        if (operation->CompletedSynchronously != expectCompletedSynchronously)
        {
            return;
        }

        auto error = owner_.Runtime->FactoryManager->EndRegisterStatefulServiceFactory(operation);
        TryComplete(operation->Parent, error.ToHResult());
    }

private:
    ComFabricRuntime & owner_;
    TimeSpan timeout_;
    std::wstring serviceType_;
    ComPointer<IFabricStatefulServiceFactory> factory_;
};


// ********************************************************************************************************************
// ComFabricRuntime::RegisterServiceGroupFactoryComAsyncOperationContext Implementation
//

// {889B8AFB-D901-45F3-A80E-46C24CB2BDC2}
static const GUID CLSID_RegisterServiceGroupFactoryComAsyncOperationContext =
{ 0x889b8afb, 0xd901, 0x45f3, { 0xa8, 0xe, 0x46, 0xc2, 0x4c, 0xb2, 0xbd, 0xc2 } };

class ComFabricRuntime::RegisterServiceGroupFactoryComAsyncOperationContext
    : public HostComAsyncOperationContext<
        ComFabricRuntime::RegisterServiceGroupFactoryComAsyncOperationContext,
        CLSID_RegisterServiceGroupFactoryComAsyncOperationContext>
{
      DENY_COPY(RegisterServiceGroupFactoryComAsyncOperationContext)

public:
    explicit RegisterServiceGroupFactoryComAsyncOperationContext(/* [in] */ ComFabricRuntime & owner)
        : HostComAsyncOperationContext(),
        owner_(owner),
        groupServiceType_(),
        statelessFactory_(),
        statefulFactory_(),
        timeoutHelper_()
    {
    }

    virtual ~RegisterServiceGroupFactoryComAsyncOperationContext()
    {
    }

    SfResult Initialize(
        /* [in] */ ComponentRootSPtr const & rootSPtr,
        /* [in] */ wchar_t const * groupServiceType,
        /* [in] */ IFabricServiceGroupFactory * factory,
        /* [in] */ std::uint32_t timeoutMilliseconds,
        /* [in] */ IFabricAsyncOperationCallback * callback)
    {
        SfResult hr = this->ComAsyncOperationContext::Initialize(rootSPtr, callback);
        if (hr < 0) { return hr; }

        if (groupServiceType == NULL || factory == NULL) { return HResultValues::ArgumentNull; }
        if (!ParameterValidator::IsValid(groupServiceType).IsSuccess()) { return HResultValues::InvalidArgument; }
        
        groupServiceType_ = std::wstring(groupServiceType);

        IFabricStatelessServiceFactory * statelessFactory = NULL;
        hr = factory->QueryInterface(StatelessGroupFactoryId, (void**)&statelessFactory);
        if (hr >= 0)
        {
            statelessFactory_.SetNoAddRef(statelessFactory);
        }
        
        IFabricStatefulServiceFactory * statefulFactory = NULL;
        hr = factory->QueryInterface(StatefulGroupFactoryId, (void**)&statefulFactory);
        if (hr >= 0)
        {
            statefulFactory_.SetNoAddRef(statefulFactory);
        }

        if ((statelessFactory_.GetRawPointer() == NULL) && (statefulFactory_.GetRawPointer() == NULL))
        {
            return HResultValues::InvalidArgument;
        }
        if ((statelessFactory_.GetRawPointer() != NULL) && (statefulFactory_.GetRawPointer() != NULL))
        {
            return HResultValues::InvalidArgument;
        }

        TimeSpan timeout;
        if (timeoutMilliseconds == InfiniteComTimeout)
        {
            timeout = TimeSpan::MaxValue;
        }
        else if (timeoutMilliseconds == 0)
        {
            timeout = HostingConfig::GetConfig().ServiceFactoryRegistrationTimeout;
        }
        else
        {
            timeout = TimeSpan::FromMilliseconds(static_cast<double>(timeoutMilliseconds));
        }
        timeoutHelper_ = std::make_unique<TimeoutHelper>(timeout);

        return HResultValues::Success;
    }

    static SfResult End(/* [in] */ IFabricAsyncOperationContext * context)
    {
        if (context == NULL) { return HResultValues::ArgumentNull; }

        auto thisOperation = RegisterServiceGroupFactoryComAsyncOperationContext::FromContext(context);
        return thisOperation->Result;
    }

protected:
    void OnStart(/* [in] */ AsyncOperationSPtr const & proxySPtr)
    {
        if (statelessFactory_.GetRawPointer() != NULL)
        {
            auto operation = owner_.Runtime->FactoryManager->BeginRegisterStatelessServiceFactory(
                groupServiceType_,
                statelessFactory_,
                timeoutHelper_->GetRemainingTime(),
                [this](AsyncOperationSPtr const & operation){ this->FinishRegisterStatelessServiceFactory(operation, false); },
                proxySPtr);
            FinishRegisterStatelessServiceFactory(operation, true);
        }
        else
        {
            ASSERT_IF(statefulFactory_.GetRawPointer() == NULL, "StatefulFactory must be valid.");
            auto operation = owner_.Runtime->FactoryManager->BeginRegisterStatefulServiceFactory(
                groupServiceType_,
                statefulFactory_,
                timeoutHelper_->GetRemainingTime(),
                [this](AsyncOperationSPtr const & operation){ this->FinishRegisterStatefulServiceFactory(operation, false); },
                proxySPtr);
            FinishRegisterStatefulServiceFactory(operation, true);
        }
    }

private:
    void FinishRegisterStatelessServiceFactory(AsyncOperationSPtr const & operation, bool expectCompletedSynchronously)
    {
        if (operation->CompletedSynchronously != expectCompletedSynchronously)
        {
            return;
        }

        auto error = owner_.Runtime->FactoryManager->EndRegisterStatelessServiceFactory(operation);
        TryComplete(operation->Parent, error.ToHResult());
    }

    void FinishRegisterStatefulServiceFactory(AsyncOperationSPtr const & operation, bool expectCompletedSynchronously)
    {
        if (operation->CompletedSynchronously != expectCompletedSynchronously)
        {
            return;
        }

        auto error = owner_.Runtime->FactoryManager->EndRegisterStatefulServiceFactory(operation);
        TryComplete(operation->Parent, error.ToHResult());
    }
private:
    ComFabricRuntime & owner_;
    std::unique_ptr<TimeoutHelper> timeoutHelper_;
    std::wstring groupServiceType_;
    ComPointer<IFabricStatelessServiceFactory> statelessFactory_;
    ComPointer<IFabricStatefulServiceFactory> statefulFactory_;
};

// ********************************************************************************************************************
// ComFabricRuntime Implementation
//

ComFabricRuntime::ComFabricRuntime(FabricRuntimeImplSPtr const & fabricRuntime)
    : IFabricRuntime(),
    ComUnknownBase(),
    fabricRuntime_(fabricRuntime)
{
}

ComFabricRuntime::~ComFabricRuntime()
{   
    fabricRuntime_->Host.UnregisterRuntimeAsync(fabricRuntime_->RuntimeId);
    TraceNoise(
        TraceTaskCodes::Hosting,
        "ComFabricRuntime",
        "ComFabricRuntime::Destructed RuntimeId={0}",
        fabricRuntime_->RuntimeId);
}

SfResult ComFabricRuntime::BeginRegisterStatelessServiceFactory(
    /* [in] */ wchar_t const * serviceType,
    /* [in] */ IFabricStatelessServiceFactory *factory,
    /* [in] */ std::uint32_t timeoutMilliseconds,
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    ComPointer<IUnknown> rootCPtr;
    SfResult hr = this->QueryInterface(IID_IUnknown, (void**)rootCPtr.InitializationAddress());
    if (hr < 0) { return ComUtility::OnPublicApiReturn(hr); }

    auto root = std::make_shared<ComComponentRoot<IUnknown>>(std::move(rootCPtr));

    ComPointer<RegisterStatelessServiceFactoryComAsyncOperationContext> operation 
        = make_com<RegisterStatelessServiceFactoryComAsyncOperationContext>(*this);
    hr = operation->Initialize(
        root,
        serviceType,
        factory,
        timeoutMilliseconds,
        callback);
    if (hr < 0) { return ComUtility::OnPublicApiReturn(hr); }

    return ComUtility::OnPublicApiReturn(ComAsyncOperationContext::StartAndDetach(std::move(operation), context));
}
        
SfResult ComFabricRuntime::EndRegisterStatelessServiceFactory(
    /* [in] */ IFabricAsyncOperationContext *context)
{
    return ComUtility::OnPublicApiReturn(RegisterStatelessServiceFactoryComAsyncOperationContext::End(context));
}

SfResult ComFabricRuntime::RegisterStatelessServiceFactory(
    /* [string][in] */ wchar_t const * serviceType,
    /* [in] */ IFabricStatelessServiceFactory *factory)
{
    auto waiter = std::make_shared<ComAsyncOperationWaiter>();
    ComPointer<IFabricAsyncOperationContext> context;

    SfResult hr = this->BeginRegisterStatelessServiceFactory(
        serviceType,
        factory,
        0,  // use default from the configuration
        waiter->GetAsyncOperationCallback([this, waiter](IFabricAsyncOperationContext * context)
        {
            auto hr = this->EndRegisterStatelessServiceFactory(context);
            waiter->SetHRESULT(hr);
            waiter->Set();
        }),
        context.InitializationAddress());
    if (hr < 0)
    {
        return ComUtility::OnPublicApiReturn(hr);
    }
    else
    {
        waiter->WaitOne();
        return ComUtility::OnPublicApiReturn(waiter->GetHRESULT());
    }
}

SfResult ComFabricRuntime::BeginRegisterStatefulServiceFactory(
    /* [in] */ wchar_t const * serviceType,
    /* [in] */ IFabricStatefulServiceFactory *factory,
    /* [in] */ std::uint32_t timeoutMilliseconds,
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    ComPointer<IUnknown> rootCPtr;
    SfResult hr = this->QueryInterface(IID_IUnknown, (void**)rootCPtr.InitializationAddress());
    if (hr < 0) { return ComUtility::OnPublicApiReturn(hr); }

    ComponentRootSPtr root = std::make_shared<ComComponentRoot<IUnknown>>(std::move(rootCPtr));

    ComPointer<RegisterStatefulServiceFactoryComAsyncOperationContext> operation 
        = make_com<RegisterStatefulServiceFactoryComAsyncOperationContext>(*this);
    hr = operation->Initialize(
        root,
        serviceType,
        factory,
        timeoutMilliseconds,
        callback);
    if (hr < 0) { return ComUtility::OnPublicApiReturn(hr); }

    return ComUtility::OnPublicApiReturn(ComAsyncOperationContext::StartAndDetach(std::move(operation), context));
}
        
SfResult ComFabricRuntime::EndRegisterStatefulServiceFactory(
    /* [in] */ IFabricAsyncOperationContext *context)
{
    return ComUtility::OnPublicApiReturn(RegisterStatefulServiceFactoryComAsyncOperationContext::End(context));
}

SfResult ComFabricRuntime::RegisterStatefulServiceFactory(
    /* [string][in] */ wchar_t const * serviceType,
    /* [in] */ IFabricStatefulServiceFactory *factory)
{
    auto waiter = std::make_shared<ComAsyncOperationWaiter>();
    ComPointer<IFabricAsyncOperationContext> context;

    SfResult hr = this->BeginRegisterStatefulServiceFactory(
        serviceType,
        factory,
        0, // use default from the configuration
        waiter->GetAsyncOperationCallback([this, waiter](IFabricAsyncOperationContext * context)
        {
            auto hr = this->EndRegisterStatefulServiceFactory(context);
            waiter->SetHRESULT(hr);
            waiter->Set();
        }),
        context.InitializationAddress());
    if (hr < 0)
    {
        return ComUtility::OnPublicApiReturn(hr);
    }
    else
    {
        waiter->WaitOne();
        return ComUtility::OnPublicApiReturn(waiter->GetHRESULT());
    }
}
 
SfResult ComFabricRuntime::CreateServiceGroupFactoryBuilder(
    /* [retval][out] */ IFabricServiceGroupFactoryBuilder ** builder)
{
    ComPointer<IFabricCodePackageActivationContext> activationContext;

    auto hr = ApplicationHostContainer::FabricGetActivationContext(IID_IFabricCodePackageActivationContext, activationContext.VoidInitializationAddress());

    if (hr < 0)
    {
        // no activation context, we either run in ad-hoc mode and there is not context
        // or this is a CodePackageHost and the CreateServiceGroupFactory should have been detoured
        return ComUtility::OnPublicApiReturn(::CreateServiceGroupFactoryBuilder(nullptr, builder));
    }
    else
    {
        return ComUtility::OnPublicApiReturn(::CreateServiceGroupFactoryBuilder(activationContext.GetRawPointer(), builder));
    }
}

SfResult ComFabricRuntime::BeginRegisterServiceGroupFactory(
    /* [in] */ wchar_t const * groupServiceType,
    /* [in] */ IFabricServiceGroupFactory *factory,
    /* [in] */ std::uint32_t timeoutMilliseconds,
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    ComPointer<IUnknown> rootCPtr;
    SfResult hr = this->QueryInterface(IID_IUnknown, (void**)rootCPtr.InitializationAddress());
    if (hr < 0) { return ComUtility::OnPublicApiReturn(hr); }

    ComponentRootSPtr root = std::make_shared<ComComponentRoot<IUnknown>>(std::move(rootCPtr));

    ComPointer<RegisterServiceGroupFactoryComAsyncOperationContext> operation 
        = make_com<RegisterServiceGroupFactoryComAsyncOperationContext>(*this);
    hr = operation->Initialize(
        root,
        groupServiceType,
        factory,
        timeoutMilliseconds,
        callback);
    if (hr < 0) { return ComUtility::OnPublicApiReturn(hr); }

    return ComUtility::OnPublicApiReturn(ComAsyncOperationContext::StartAndDetach(std::move(operation), context));
}
        
SfResult ComFabricRuntime::EndRegisterServiceGroupFactory(
    /* [in] */ IFabricAsyncOperationContext *context)
{
    return ComUtility::OnPublicApiReturn(RegisterServiceGroupFactoryComAsyncOperationContext::End(context));
}

SfResult ComFabricRuntime::RegisterServiceGroupFactory(
    /* [string][in] */ wchar_t const * groupServiceType,
    /* [retval][out] */ IFabricServiceGroupFactory * factory)
{
    auto waiter = std::make_shared<ComAsyncOperationWaiter>();
    ComPointer<IFabricAsyncOperationContext> context;

    SfResult hr = this->BeginRegisterServiceGroupFactory(
        groupServiceType,
        factory,
        0, // use default from the configuration,
        waiter->GetAsyncOperationCallback([this, waiter](IFabricAsyncOperationContext * context)
        {
            auto hr = this->EndRegisterServiceGroupFactory(context);
            waiter->SetHRESULT(hr);
            waiter->Set();
        }),
        context.InitializationAddress());
    if (hr < 0)
    {
        return ComUtility::OnPublicApiReturn(hr);
    }
    else
    {
        waiter->WaitOne();
        return ComUtility::OnPublicApiReturn(waiter->GetHRESULT());
    }
}
