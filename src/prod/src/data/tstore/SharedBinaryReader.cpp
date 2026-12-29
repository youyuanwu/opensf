// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CollectionTypes.h"

import std;
import opensf.common.tracing;

#define SharedBinaryReader_TAG 'twBS'

using namespace Data::TStore;
using namespace Data::Utilities;

SharedBinaryReader::SharedBinaryReader(__in KBuffer& buffer)
    :BinaryReader(buffer, GetThisAllocator())
{
}

SharedBinaryReader::~SharedBinaryReader()
{
}

NTSTATUS SharedBinaryReader::Create(
    __in KAllocator& allocator,
    __in KBuffer& buffer,
    __out SharedBinaryReader::SPtr& result)
{
    NTSTATUS status;
    SPtr output = _new(SharedBinaryReader_TAG, allocator) SharedBinaryReader(buffer);

    if (!output)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    status = output->Status();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    result = std::move(output);
    return STATUS_SUCCESS;
}
