//-----------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//-----------------------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/EnvironmentMap.h"
#include "Common/FormatHandler.h"
#include "Common/Global.h"
#include "Common/Guid.h"
#include "Common/Win32Types.h"
#include "Hosting2/Constants.h"
#include "ServiceModel/PublicApiHelper.h"

import std;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.hosting.com;
import opensf.hosting.guest;
import opensf.hosting.hosts;

using namespace std;
using namespace Common;
using namespace ServiceModel;
using namespace Hosting2;

StringLiteral const TraceType("ComGuestServiceReplica");

ComGuestServiceReplica::ComGuestServiceReplica(
    IGuestServiceTypeHost & typeHost,
    wstring const & serviceName,
    wstring const & serviceTypeName,
    Guid const & partitionId,
    ::FABRIC_REPLICA_ID replicaId)
    : IGuestServiceReplica()
    , ComUnknownBase()
    , typeHost_(typeHost)
    , serviceName_(serviceName)
    , serviceTypeName_(serviceTypeName)
    , partitionId_(partitionId)
    , replicaId_(replicaId)
    , currenRole_(FABRIC_REPLICA_ROLE_UNKNOWN)
    , endpointsAsJsonStr_()
    , partition_()
    , hasReportedFault_(false)
    , isActivationInProgress_(false)
    , isDeactivationInProgress_(false)
    , eventRegistrationHandle_(0)
    , serviceTraceInfo_(BuildTraceInfo(serviceTypeName, serviceName, partitionId, replicaId))
    , dummyReplicator_()
    , partitionName_()
{
}

ComGuestServiceReplica::~ComGuestServiceReplica()
{
}

Win32Long ComGuestServiceReplica::BeginOpen(
    /* [in] */ FABRIC_REPLICA_OPEN_MODE,
    /* [in] */ IFabricStatefulServicePartition *partition,
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    WriteNoise(TraceType, "BeginOpen {0}", serviceTraceInfo_);

    IFabricStatefulServicePartition2 * partition2;
    auto hr = partition->QueryInterface(&partition2);

    ASSERT_IF(hr < 0, "Partition must implement IFabricStatefulServicePartition2");

    partition_.SetAndAddRef(partition2);
    FABRIC_SERVICE_PARTITION_INFORMATION const * partitionInfo;
    hr = partition_->GetPartitionInfo(&partitionInfo);
    ASSERT_IF(hr < 0, "Unable to get partition information");

    if (partitionInfo->Kind == FABRIC_SERVICE_PARTITION_KIND_NAMED)
    {
        FABRIC_NAMED_PARTITION_INFORMATION * namedPartitionInfo = (FABRIC_NAMED_PARTITION_INFORMATION *)partitionInfo->Value;
        partitionName_= namedPartitionInfo->Name;
    }
    return ComCompletedOperationHelper::BeginCompletedComOperation(callback, context);
}

Win32Long ComGuestServiceReplica::EndOpen(
    /* [in] */ IFabricAsyncOperationContext *context,
    /* [retval][out] */ IFabricReplicator **replicator)
{
    WriteNoise(TraceType, "EndOpen {0}", serviceTraceInfo_);

    Win32Long hr = ComCompletedOperationHelper::EndCompletedComOperation(context);
    if (hr < 0) { return ComUtility::OnPublicApiReturn(hr); }

    dummyReplicator_ = CreateGuestReplicator(serviceName_, partitionId_, replicaId_);

    return dummyReplicator_->QueryInterface(IID_IFabricReplicator, (void**)(replicator));
}

Win32Long ComGuestServiceReplica::BeginChangeRole(
    /* [in] */ FABRIC_REPLICA_ROLE newRole,
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    WriteNoise(
        TraceType, 
        "BeginChangeRole: {0}, CurrentRole={1}, NewRole={2}.", 
        serviceTraceInfo_, 
        currenRole_,
        newRole);

    if (typeHost_.HostContext.IsCodePackageActivatorHost == false)
    {
        currenRole_ = newRole;
        return ComCompletedOperationHelper::BeginCompletedComOperation(callback, context);
    }

    Win32Long hr;
    if (newRole == FABRIC_REPLICA_ROLE_PRIMARY)
    {
        isActivationInProgress_ = true;
        EnvironmentMap envMap;
        ScopedHeap heap;
        FABRIC_STRING_MAP environment = {};

        auto epoch = dummyReplicator_->GetCurrentEpoch();
        envMap[Constants::EnvironmentVariable::Epoch] = Common::wformatString(L"{0}:{1}", epoch.DataLossNumber, epoch.ConfigurationNumber);

        if (!partitionName_.empty())
        {
            envMap[Constants::EnvironmentVariable::ReplicaName] = partitionName_;
        }

        auto error = PublicApiHelper::ToPublicApiStringMap(heap, envMap, environment);
        if (!error.IsSuccess())
        {
            WriteNoise(
                TraceType, 
                "BeginChangeRole: Getting Epoch failed. {0}", 
                error);

            return ComUtility::OnPublicApiReturn(error.ToHResult());
        }

        hr = typeHost_.ActivationManager->BeginActivateCodePackagesAndWaitForEvent(
            &environment /* custom environment */,
            HostingConfig::GetConfig().ActivationTimeout.get_Milliseconds(),
            callback,
            context);
    }
    else if (currenRole_ == FABRIC_REPLICA_ROLE_PRIMARY)
    {
        isDeactivationInProgress_ = true;
        this->UnregisterForEvents();

        hr = typeHost_.ActivationManager->BeginDeactivateCodePackages(
                HostingConfig::GetConfig().ActivationTimeout.get_Milliseconds(),
                callback,
                context);
    }
    else
    {
        hr = ComCompletedOperationHelper::BeginCompletedComOperation(callback, context);
    }

    currenRole_ = newRole;
    return hr;
}

Win32Long ComGuestServiceReplica::EndChangeRole(
    /* [in] */ IFabricAsyncOperationContext *context,
    /* [retval][out] */ IFabricStringResult **serviceAddress)
{
    WriteNoise(
        TraceType, 
        "EndChangeRole: ServiceName={0}, NewRole={1}.", 
        serviceTraceInfo_, 
        currenRole_);

    if (typeHost_.HostContext.IsCodePackageActivatorHost == false)
    {
        return ComCompletedOperationHelper::EndCompletedComOperation(context);
    }

    Win32Long hr;
    if (isActivationInProgress_)
    {
        isActivationInProgress_ = false;
        hr = typeHost_.ActivationManager->EndActivateCodePackagesAndWaitForEvent(context);
        if(hr == HResultValues::Success)
        {
            this->RegisterForEvents();
        }
    }
    else if (isDeactivationInProgress_)
    {
        isDeactivationInProgress_ = false;
        hr = typeHost_.ActivationManager->EndDeactivateCodePackages(context);
    }
    else
    {
        hr = ComCompletedOperationHelper::EndCompletedComOperation(context);
    }

    if (hr < 0)
    { 
        return ComUtility::OnPublicApiReturn(hr); 
    }

    auto error = EndpointsHelper::ConvertToJsonString(serviceTraceInfo_, typeHost_.Endpoints, endpointsAsJsonStr_);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    return ComStringResult::ReturnStringResult(endpointsAsJsonStr_, serviceAddress);
}

Win32Long ComGuestServiceReplica::BeginClose(
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    WriteNoise(TraceType, "BeginClose: {0}", serviceTraceInfo_);

    if (typeHost_.HostContext.IsCodePackageActivatorHost == false)
    {
        return ComCompletedOperationHelper::BeginCompletedComOperation(callback, context);
    }

    this->UnregisterForEvents();

    //
    // If replica has reported fault, it means one of CPs
    // continuous failure has exceeded failure threshold
    // and we want to trigger failover. Skip deativating
    // other CPs. If replica gets placed on other node 
    // (unlikely for stateful replica) then these CPs will
    // get deactivated as part of SP deactivation.
    //
    if (hasReportedFault_.load() == true)
    {
        return ComCompletedOperationHelper::BeginCompletedComOperation(callback, context);
    }

    return typeHost_.ActivationManager->BeginDeactivateCodePackages(
        HostingConfig::GetConfig().ActivationTimeout.get_Milliseconds(),
        callback,
        context);
}

Win32Long ComGuestServiceReplica::EndClose(
    /* [in] */ IFabricAsyncOperationContext *context)
{
    Win32Long hr;
    if (typeHost_.HostContext.IsCodePackageActivatorHost == true &&
        hasReportedFault_.load() == false)
    {
        hr = typeHost_.ActivationManager->EndDeactivateCodePackages(context);
    }
    else
    {
        hr = ComCompletedOperationHelper::EndCompletedComOperation(context);
    }

    auto error = ErrorCode::FromHResult(hr);
    WriteTrace(
        error.ToLogLevel(),
        TraceType,
        "EndClose {0}. Error={1}",
        serviceTraceInfo_,
        error);

    return ComUtility::OnPublicApiReturn(hr);
}

void ComGuestServiceReplica::Abort(void)
{
    WriteNoise(TraceType, "Aborted {0}", serviceTraceInfo_);

    if (typeHost_.HostContext.IsCodePackageActivatorHost == true)
    {
        this->UnregisterForEvents();

        //
        // If replica has reported fault, it means one of CPs
        // continuous failure has exceeded failure threshold
        // and we want to trigger failover. Skip deativating
        // other CPs. If replica gets placed on other node 
        // (unlikely for stateful replica) then these CPs will
        // get deactivated as part of SP deactivation.
        //
        if (hasReportedFault_.load() == false)
        {
            typeHost_.ActivationManager->AbortCodePackages();
        }
    }
}

void ComGuestServiceReplica::OnActivatedCodePackageTerminated(
    CodePackageEventDescription && eventDesc)
{
    WriteWarning(
        TraceType,
        "OnActivatedCodePackageTerminated - Reporting FaultTransient: {0}. {1}",
        serviceTraceInfo_,
        eventDesc);

    // TODO: Report Health.
    hasReportedFault_.store(true);
    partition_->ReportFault(FABRIC_FAULT_TYPE_TRANSIENT);
}

std::wstring ComGuestServiceReplica::BuildTraceInfo(
    wstring const & serviceName,
    wstring const & serviceTypeName,
    Guid const & partitionId,
    FABRIC_REPLICA_ID instanceId)
{
    auto traceInfo = wformatString(
        "ServiceTypeName={0}, ServiceName={1}, PartitionId={2}, ReplicaId={3}",
        serviceTypeName,
        serviceName,
        partitionId,
        instanceId);

    return move(traceInfo);
}

void ComGuestServiceReplica::RegisterForEvents()
{
    ComPointer<IGuestServiceReplica> eventHandler;
    eventHandler.SetAndAddRef(this);

    typeHost_.ActivationManager->RegisterServiceReplica(eventHandler, eventRegistrationHandle_);
}

void ComGuestServiceReplica::UnregisterForEvents()
{
    typeHost_.ActivationManager->UnregisterServiceReplicaOrInstance(eventRegistrationHandle_);
}

bool ComGuestServiceReplica::Test_IsReplicaFaulted()
{
    return (hasReportedFault_.load() == true);
}

void ComGuestServiceReplica::Test_SetReplicaFaulted(bool value)
{
    hasReportedFault_.store(value);
}
