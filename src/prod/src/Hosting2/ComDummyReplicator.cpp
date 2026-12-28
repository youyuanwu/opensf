//-----------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//-----------------------------------------------------------------------------

#include "Common/FormatHandler.h"
#include "Common/Guid.h"
#include "Common/Win32Types.h"

import std;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.hosting.com;
import opensf.hosting.guest;

using namespace std;
using namespace Common;
using namespace Hosting2;

StringLiteral const TraceType("ComDummyReplicator");

ComDummyReplicator::ComDummyReplicator(
    wstring const & serviceName,
    Guid const & partitionId,
    FABRIC_REPLICA_ID replicaId)
    : IFabricPrimaryReplicator()
    , ComUnknownBase()
    , traceId_(wformatString("{0}:{1}:{2}", serviceName, partitionId, replicaId))
{
    currentEpoch_ = {0};
    WriteNoise(TraceType, traceId_, "ctor");
}

ComDummyReplicator::~ComDummyReplicator()
{
    WriteNoise(TraceType, traceId_, "dtor");
}

FABRIC_EPOCH ComDummyReplicator::GetCurrentEpoch()
{
    return currentEpoch_;
}

Win32Long ComDummyReplicator::BeginOpen(
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    WriteNoise(TraceType, traceId_, "BeginOpen");

    return ComCompletedOperationHelper::BeginCompletedComOperation(callback, context);
}

Win32Long ComDummyReplicator::EndOpen(
    /* [in] */ IFabricAsyncOperationContext *context,
    /* [retval][out] */ IFabricStringResult **replicationAddress)
{
    WriteNoise(TraceType, traceId_, "EndOpen");

    auto hr = ComCompletedOperationHelper::EndCompletedComOperation(context);
    if (hr < 0)
    { 
        return ComUtility::OnPublicApiReturn(hr); 
    }

    return ComStringResult::ReturnStringResult(wstring(), replicationAddress);
}

Win32Long ComDummyReplicator::BeginChangeRole(
    /* [in] */ const FABRIC_EPOCH *epoch,
    /* [in] */ FABRIC_REPLICA_ROLE,
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    WriteNoise(TraceType, traceId_, "BeginChangeRole");

    currentEpoch_ = *epoch;
    return ComCompletedOperationHelper::BeginCompletedComOperation(callback, context);
}

Win32Long ComDummyReplicator::EndChangeRole(
    /* [in] */ IFabricAsyncOperationContext *context)
{
    WriteNoise(TraceType, traceId_, "EndChangeRole");

    auto hr = ComCompletedOperationHelper::EndCompletedComOperation(context);
    return ComUtility::OnPublicApiReturn(hr);
}

Win32Long ComDummyReplicator::BeginUpdateEpoch(
    /* [in] */ const FABRIC_EPOCH *epoch,
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    WriteNoise(TraceType, traceId_, "BeginUpdateEpoch");

    currentEpoch_ = *epoch;
    return ComCompletedOperationHelper::BeginCompletedComOperation(callback, context);
}

Win32Long ComDummyReplicator::EndUpdateEpoch(
    /* [in] */ IFabricAsyncOperationContext *context)
{
    WriteNoise(TraceType, traceId_, "EndUpdateEpoch");

    auto hr = ComCompletedOperationHelper::EndCompletedComOperation(context);
    return ComUtility::OnPublicApiReturn(hr);
}

Win32Long ComDummyReplicator::BeginClose(
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    WriteNoise(TraceType, traceId_, "BeginClose");

    return ComCompletedOperationHelper::BeginCompletedComOperation(callback, context);
}

Win32Long ComDummyReplicator::EndClose(
    /* [in] */ IFabricAsyncOperationContext *context)
{
    WriteNoise(TraceType, traceId_, "EndClose");

    auto hr = ComCompletedOperationHelper::EndCompletedComOperation(context);
    return ComUtility::OnPublicApiReturn(hr);
}

void ComDummyReplicator::Abort(void)
{
    WriteNoise(TraceType, traceId_, "Aborted");
}

Win32Long ComDummyReplicator::GetCurrentProgress(
    /* [out] */ FABRIC_SEQUENCE_NUMBER *lastSequenceNumber)
{
    WriteNoise(TraceType, traceId_, "GetCurrentProgress");

    *lastSequenceNumber = 0;

    return HResultValues::Success;
}

Win32Long ComDummyReplicator::GetCatchUpCapability(
    /* [out] */ FABRIC_SEQUENCE_NUMBER *fromSequenceNumber)
{
    WriteNoise(TraceType, traceId_, "GetCatchUpCapability");

    *fromSequenceNumber = 0;

    return HResultValues::Success;
}

Win32Long ComDummyReplicator::BeginOnDataLoss(
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    WriteNoise(TraceType, traceId_, "BeginOnDataLoss");

    return ComCompletedOperationHelper::BeginCompletedComOperation(callback, context);
}

Win32Long ComDummyReplicator::EndOnDataLoss(
    /* [in] */ IFabricAsyncOperationContext *context,
    /* [retval][out] */ uint8_t *isStateChanged)
{
    WriteNoise(TraceType, traceId_, "EndOnDataLoss");

    auto hr = ComCompletedOperationHelper::EndCompletedComOperation(context);
    if (hr < 0)
    {
        return ComUtility::OnPublicApiReturn(hr);
    }

    *isStateChanged = false;

    return HResultValues::Success;
}

Win32Long ComDummyReplicator::UpdateCatchUpReplicaSetConfiguration(
    /* [in] */ const FABRIC_REPLICA_SET_CONFIGURATION *,
    /* [in] */ const FABRIC_REPLICA_SET_CONFIGURATION *)
{
    WriteNoise(TraceType, traceId_, "UpdateCatchUpReplicaSetConfiguration");

    return HResultValues::Success;
}

Win32Long ComDummyReplicator::BeginWaitForCatchUpQuorum(
    /* [in] */ FABRIC_REPLICA_SET_QUORUM_MODE,
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    WriteNoise(TraceType, traceId_, "BeginWaitForCatchUpQuorum");

    return ComCompletedOperationHelper::BeginCompletedComOperation(callback, context);
}

Win32Long ComDummyReplicator::EndWaitForCatchUpQuorum(
    /* [in] */ IFabricAsyncOperationContext *context)
{
    WriteNoise(TraceType, traceId_, "EndWaitForCatchUpQuorum");

    auto hr = ComCompletedOperationHelper::EndCompletedComOperation(context);
    return ComUtility::OnPublicApiReturn(hr);
}

Win32Long ComDummyReplicator::UpdateCurrentReplicaSetConfiguration(
    /* [in] */ const FABRIC_REPLICA_SET_CONFIGURATION *)
{
    WriteNoise(TraceType, traceId_, "UpdateCurrentReplicaSetConfiguration");

    return HResultValues::Success;
}

Win32Long ComDummyReplicator::BeginBuildReplica(
    /* [in] */ const FABRIC_REPLICA_INFORMATION *,
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    WriteNoise(TraceType, traceId_, "BeginBuildReplica");

    return ComCompletedOperationHelper::BeginCompletedComOperation(callback, context);
}

Win32Long ComDummyReplicator::EndBuildReplica(
    /* [in] */ IFabricAsyncOperationContext *context)
{
    WriteNoise(TraceType, traceId_, "EndBuildReplica");

    auto hr = ComCompletedOperationHelper::EndCompletedComOperation(context);
    return ComUtility::OnPublicApiReturn(hr);
}

Win32Long ComDummyReplicator::RemoveReplica(
    /* [in] */ FABRIC_REPLICA_ID replicaId)
{
    WriteNoise(TraceType, traceId_, "RemoveReplica: {0}", replicaId);

    return HResultValues::Success;
}
