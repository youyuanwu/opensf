// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "OperationTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data;
using namespace Data::Utilities;

NTSTATUS ComProxyOperationData::Create(
    __in ULONG count,
    __in FABRIC_OPERATION_DATA_BUFFER const * const buffers,
    __in KAllocator & allocator,
    __out OperationData::CSPtr & result)
{
    if (!buffers)
    {
        return STATUS_ACCESS_VIOLATION;
    }

    NTSTATUS status = STATUS_SUCCESS;
    KArray<KBuffer::CSPtr> bufferArray(allocator);

    if (!NT_SUCCESS(bufferArray.Status()))
    {
        return bufferArray.Status();
    }

    for (ULONG i = 0; i < count; i++)
    {
        auto const & source = buffers[i];
        if (source.BufferSize && !source.Buffer) return STATUS_ACCESS_VIOLATION;

        KBuffer::SPtr buffer;
        status = KBuffer::Create(
            source.BufferSize,
            buffer,
            allocator,
            OPERATIONDATA_TAG);

        if (!NT_SUCCESS(status))
        {
            return status;
        }

        if (source.BufferSize)
            std::memcpy(buffer->GetBuffer(), source.Buffer, source.BufferSize);

        status = bufferArray.Append(buffer.RawPtr());

        if (!NT_SUCCESS(status))
        {
            return status;
        }
    }

    result = OperationData::Create(bufferArray, allocator);

    return status;
}
