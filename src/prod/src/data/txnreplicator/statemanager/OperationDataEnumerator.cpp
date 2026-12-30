// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "MetadataTypes.h"

import std;
import opensf.common.tracing;

using namespace Data;
using namespace StateManager;

ktl::StatusCode OperationDataEnumerator::Create(
    /* [in] */ KAllocator& allocator,
    /* [out] */ SPtr & result)
{
    result = _new(OPERATION_DATA_ENUMERATOR, allocator) OperationDataEnumerator();

    if (result == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    if (!ktl::status::succeeded(result->Status()))
    {
        return (SPtr(std::move(result)))->Status();
    }

    return STATUS_SUCCESS;
}

Utilities::OperationData::CSPtr OperationDataEnumerator::Current()
{
    KInvariant(static_cast<size_t>(currentIndex_) < bufferCollection_.size());
    auto data = Utilities::OperationData::Create(GetThisAllocator());
    data->Append(*bufferCollection_[currentIndex_]);
    return data.RawPtr();
}

bool OperationDataEnumerator::MoveNext()
{
    // Make sure read phase starts and any add operation should asset
    if (isReadCalled_ == false)
    {
        isReadCalled_ = true;
    }

    if (static_cast<size_t>(currentIndex_ + 1) < bufferCollection_.size())
    {
        currentIndex_++;
        return true;
    }

    return false;
}

ktl::StatusCode OperationDataEnumerator::Add(/* [in] */ KBuffer const & buffer)
{
    ASSERT_IFNOT(
        isReadCalled_ == false,
        "OperationDataEnumerator: Add: Reader should not start at this point. IsReadCalled: {0}",
        isReadCalled_);
    try { bufferCollection_.emplace_back(&buffer); }
    catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
    return STATUS_SUCCESS;
}

OperationDataEnumerator::OperationDataEnumerator() = default;

OperationDataEnumerator::~OperationDataEnumerator()
{
}
