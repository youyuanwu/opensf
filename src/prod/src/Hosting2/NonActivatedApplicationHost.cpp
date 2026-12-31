// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/Guid.h"
#include "Common/StringLiteral.h"

import std;
import opensf.common.error;
import opensf.common.tracing;
import opensf.hosting.hosts;

using namespace Common;
using namespace ServiceModel;
using namespace Hosting2;

StringLiteral const TraceType("NonActivatedApplicationHost");

// ********************************************************************************************************************
// NonActivatedApplicationHost Implementation
//

NonActivatedApplicationHost::NonActivatedApplicationHost(
    std::wstring const & hostId,
    KtlSystem * ktlSystem,
    std::wstring const & runtimeServiceAddress)
     : ApplicationHost(
        ApplicationHostContext(
            hostId, 
            ApplicationHostType::NonActivated, 
            false /* isContainerHost */,
            false /* isCodePackageActivatorHost */),
        runtimeServiceAddress,
        nullptr,
        L"",
        (ktlSystem != nullptr), // useSystemServiceSharedLogSettings
        ktlSystem)
{
}

NonActivatedApplicationHost::~NonActivatedApplicationHost()
{
}

ErrorCode NonActivatedApplicationHost::Create(
    KtlSystem * ktlSystem,
    std::wstring const & runtimeServiceAddress,
    /* [out] */ ApplicationHostSPtr & applicationHost)
{
    std::wstring hostId = Guid::NewGuid().ToString();
    WriteNoise(
        TraceType,
        "Creating NonActivatedApplicationHost: HostId={0}",
        hostId);

    applicationHost = std::make_shared<NonActivatedApplicationHost>(hostId, ktlSystem, runtimeServiceAddress);
    return ErrorCode(ErrorCodeValue::Success);
}

ErrorCode NonActivatedApplicationHost::Create2(
    KtlSystem * ktlSystem,
    std::wstring const & runtimeServiceAddress,
    std::wstring const & hostId,
    /* [out] */ ApplicationHostSPtr & applicationHost)
{
    WriteNoise(
        TraceType,
        "Creating NonActivatedApplicationHost: HostId={0}",
        hostId);

    applicationHost = std::make_shared<NonActivatedApplicationHost>(hostId, ktlSystem, runtimeServiceAddress);
    return ErrorCode(ErrorCodeValue::Success);
}

ErrorCode NonActivatedApplicationHost::OnCreateAndAddFabricRuntime(
    FabricRuntimeContextUPtr const & fabricRuntimeContextUPtr,    
    ComPointer<IFabricProcessExitHandler> const & fabricExitHandler,
    /* [out] */ FabricRuntimeImplSPtr & fabricRuntime)
{
    if (fabricRuntimeContextUPtr)
    {
        auto error = ErrorCode(ErrorCodeValue::InvalidArgument);
        WriteWarning(
            TraceType,
            TraceId,
            "OnCreateFabricRuntime: FabricRuntimeContext {0} must not be supplied. ErrorCode={1}",
            *fabricRuntimeContextUPtr,
            error);
        return error;
    }

    std::wstring runtimeId = Guid::NewGuid().ToString();
    fabricRuntime = std::make_shared<FabricRuntimeImpl>(
        *this, /* ComponentRoot & */
        *this, /* ApplicationHost & */
        FabricRuntimeContext(runtimeId, this->HostContext, CodePackageContext()),
        fabricExitHandler);

    auto error = this->AddFabricRuntime(fabricRuntime);        

    WriteTrace(
        error.ToLogLevel(),
        TraceType,
        TraceId,
        "RuntimeTableObj.AddPending: ErrorCode={0}, FabricRuntime={1}", 
        error,
        static_cast<void*>(fabricRuntime.get())); 

    return error;
}

Common::ErrorCode NonActivatedApplicationHost::OnGetCodePackageActivationContext(
    CodePackageContext const & codeContext,
    /* [out] */ CodePackageActivationContextSPtr &)
{
    Assert::CodingError(
        "NonActivatedApplicationHost::OnGetCodePackageActivationContext should never be called. CodePackage {0}",
        codeContext);
}

Common::ErrorCode NonActivatedApplicationHost::OnUpdateCodePackageContext(
    CodePackageContext const & codeContext)
{
    Assert::CodingError(
        "NonActivatedApplicationHost::OnUpdateCodePackageContext should never be called. CodePackage {0}",
        codeContext);
}
