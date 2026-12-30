// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "ProviderTestTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data; 
using namespace Data::Utilities;
using namespace TxnReplicator::TestCommon;

ktl::StatusCode TestStateProviderProperties::Create(
    /* [in] */ KAllocator & allocator,
    /* [out] */ SPtr & result) noexcept
{
    result = _new(TEST_STATE_PROVIDER_PROPERTIES_TAG, allocator) TestStateProviderProperties();
    if (result == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    if (!ktl::status::succeeded(result->Status()))
    {
        // null Result while fetching failure status with no extra AddRefs or Releases; should opt very well
        return (SPtr(std::move(result)))->Status();
    }

    return STATUS_SUCCESS;
}

void TestStateProviderProperties::Write(/* [in] */ Data::Utilities::BinaryWriter & writer)
{
    // 'TestStateProviderInfo' - BlockHandle
    writer.Write(TestStateProviderPropertyName_);
    Data::Utilities::VarInt::Write(writer, Data::Utilities::BlockHandle::SerializedSize());
    testStateProviderInfoHandle_->Write(writer);
}

void TestStateProviderProperties::ReadProperty(
    /* [in] */ Data::Utilities::BinaryReader & reader,
    /* [in] */ KStringView const & property,
    /* [in] */ std::uint32_t)
{
    if (property.Compare(TestStateProviderPropertyName_) == 0)
    {
        testStateProviderInfoHandle_ = Data::Utilities::BlockHandle::Read(reader, GetThisAllocator());
    }
}

TestStateProviderProperties::TestStateProviderProperties()
    : testStateProviderInfoHandle_(nullptr)
{
}

TestStateProviderProperties::~TestStateProviderProperties()
{
}
