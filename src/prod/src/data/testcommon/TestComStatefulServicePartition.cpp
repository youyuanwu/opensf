// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "ComTestPartitionTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::TestCommon;

#define TESTSTATEFULPARTITION_TAG 'PFST'

TestComStatefulServicePartition::TestComStatefulServicePartition(/* [in] */ KGuid partitionId)
{
    Common::Guid guid(partitionId);
    singletonPartitionInfo_.Id = guid.AsGUID();
    singletonPartitionInfo_.Reserved = NULL;
    partitionInfo_.Kind = FABRIC_SERVICE_PARTITION_KIND_SINGLETON;
    partitionInfo_.Value = &singletonPartitionInfo_;
    readStatus_ = FABRIC_SERVICE_PARTITION_ACCESS_STATUS_GRANTED;
    writeStatus_ = FABRIC_SERVICE_PARTITION_ACCESS_STATUS_GRANTED;
}

TestComStatefulServicePartition::~TestComStatefulServicePartition()
{
}

TestComStatefulServicePartition::SPtr TestComStatefulServicePartition::Create(/* [in] */ KAllocator & allocator)
{
    KGuid guid;
    guid.CreateNew();
    return Create(guid, allocator);
}

TestComStatefulServicePartition::SPtr TestComStatefulServicePartition::Create(/* [in] */ KGuid partitionId, /* [in] */ KAllocator & allocator)
{
    TestComStatefulServicePartition * pointer = _new(TESTSTATEFULPARTITION_TAG, allocator)TestComStatefulServicePartition(partitionId);
    THROW_ON_ALLOCATION_FAILURE(pointer);

    return SPtr(pointer);
}

HRESULT TestComStatefulServicePartition::GetPartitionInfo(/* [out] */ const FABRIC_SERVICE_PARTITION_INFORMATION** BufferedValue)
{
    *BufferedValue = &partitionInfo_;
    return STATUS_SUCCESS;
}

HRESULT TestComStatefulServicePartition::GetReadStatus(/* [out] */ FABRIC_SERVICE_PARTITION_ACCESS_STATUS* ReadStatus)
{
    *ReadStatus = readStatus_;
    return STATUS_SUCCESS;
}

HRESULT TestComStatefulServicePartition::GetWriteStatus(/* [out] */ FABRIC_SERVICE_PARTITION_ACCESS_STATUS* WriteStatus)
{
    *WriteStatus = writeStatus_;
    return STATUS_SUCCESS;
}

HRESULT TestComStatefulServicePartition::CreateReplicator(
    /* [in] */ ::IFabricStateProvider *stateProvider,
    /* [in] */ const FABRIC_REPLICATOR_SETTINGS* ReplicatorSettings,
    /* [out] */ ::IFabricReplicator **replicator,
    /* [out] */ ::IFabricStateReplicator **stateReplicator)
{
    (void)stateProvider;
    (void)ReplicatorSettings;
    (void)replicator;
    (void)stateReplicator;
    CODING_ERROR_ASSERT(false);
    return STATUS_SUCCESS;
}

HRESULT TestComStatefulServicePartition::ReportLoad(
    /* [in] */ ULONG MetricCount,
    /* [in][size_is(MetricCount)] */ const FABRIC_LOAD_METRIC* Metrics)
{
    (void)MetricCount;
    (void)Metrics;
    CODING_ERROR_ASSERT(false);
    return STATUS_SUCCESS;
}
        
HRESULT TestComStatefulServicePartition::ReportFault(/* [in] */ FABRIC_FAULT_TYPE FaultType)
{
    (void)FaultType;
    return STATUS_SUCCESS;
}

void TestComStatefulServicePartition::SetReadStatus(FABRIC_SERVICE_PARTITION_ACCESS_STATUS readStatus)
{
    readStatus_ = readStatus;
}

void TestComStatefulServicePartition::SetWriteStatus(FABRIC_SERVICE_PARTITION_ACCESS_STATUS writeStatus)
{
    writeStatus_ = writeStatus;
}

