// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "ComOperationTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::Utilities;

Partition::Partition(/* [in] */ IFabricStatefulServicePartition & partition)
    : fabricServicePartition_()
{
    fabricServicePartition_.SetAndAddRef(&partition);
}

Partition::~Partition()
{
}

NTSTATUS Partition::Create(
    /* [in] */ IFabricStatefulServicePartition & fabricPartition,
    /* [in] */ KAllocator& allocator,
    /* [out] */ IStatefulPartition::SPtr & result)
{
    NTSTATUS status;
    SPtr output = _new(STATEFUL_SERVICE_PARTITION_TAG, allocator) Partition(fabricPartition);

    if (!output)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        return status;
    }

    status = output->Status();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    result = output.RawPtr();
    return STATUS_SUCCESS;
}

NTSTATUS Partition::ReportFault(/* [in] */ FABRIC_FAULT_TYPE faultType)
{
    HRESULT hr = fabricServicePartition_->ReportFault(faultType);
    NTSTATUS status = StatusConverter::Convert(hr);

    return status;
}

NTSTATUS Partition::GetReadStatus(/* [out] */ FABRIC_SERVICE_PARTITION_ACCESS_STATUS * readStatus)
{
    HRESULT hr = fabricServicePartition_->GetReadStatus(readStatus);
    NTSTATUS status = StatusConverter::Convert(hr);

    return status;
}

NTSTATUS Partition::GetWriteStatus(/* [out] */ FABRIC_SERVICE_PARTITION_ACCESS_STATUS * writeStatus)
{
    HRESULT hr = fabricServicePartition_->GetWriteStatus(writeStatus);
    NTSTATUS status = StatusConverter::Convert(hr);

    return status;
}

NTSTATUS Partition::GetPartitionInfo(/* [out] */ const FABRIC_SERVICE_PARTITION_INFORMATION** BufferedValue)
{
    HRESULT hr = fabricServicePartition_->GetPartitionInfo(BufferedValue);
    NTSTATUS status = StatusConverter::Convert(hr);

    return status;
}
