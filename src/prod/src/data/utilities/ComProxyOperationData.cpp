// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "OperationTypes.h"

import std;

using namespace ktl;
using namespace Data;
using namespace Data::Utilities;

ktl::StatusCode ComProxyOperationData::Create(
    /* [in] */ std::uint32_t count,
    /* [in] */ FABRIC_OPERATION_DATA_BUFFER const * const buffers,
    /* [in] */ KAllocator & allocator,
    /* [out] */ OperationData::CSPtr & result)
{
    if (!buffers)
    {
        return STATUS_ACCESS_VIOLATION;
    }

    try
    {
        auto data = OperationData::Create(allocator);
        for (auto const& source : std::span(buffers, count))
        {
            if (source.BufferSize && !source.Buffer) { return STATUS_ACCESS_VIOLATION; }
            KBuffer::SPtr buffer;
            auto status = KBuffer::Create(source.BufferSize, buffer, allocator, OPERATIONDATA_TAG);
            if (!ktl::status::succeeded(status)) { return status; }
            if (source.BufferSize) { std::memcpy(buffer->GetBuffer(), source.Buffer, source.BufferSize); }
            data->Append(*buffer);
        }
        result = data.RawPtr();
        return STATUS_SUCCESS;
    }
    catch (Exception const& error) { return error.GetStatus(); }
}
