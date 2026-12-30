// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CheckpointTypes.h"

import std;
import opensf.common.tracing;

#define METADATATABLE_Tag 'ttDM'

using namespace Data::TStore;
using namespace Data::Utilities;

std::uint32_t MyHashFunction(const std::uint32_t& Val)
{
    return ~Val;
}

MetadataTable::MetadataTable(
   /* [in] */ std::uint32_t size,
   /* [in] */ std::int64_t checkpointLSN,
   /* [in] */ HashFunctionType func)
    :checkpointLSN_(checkpointLSN),
    isClosed_(false),
    referenceCount_(1) // Start with reference count 1 to account for adding ref on creation time.
{
    ULONG32Comparer::SPtr comparerSPtr;
    ktl::StatusCode status = ULONG32Comparer::Create(this->GetThisAllocator(), comparerSPtr);
    if (!ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }
    IComparer<std::uint32_t>::SPtr keyComparerSPtr = comparerSPtr.DownCast<IComparer<std::uint32_t>>();
    
    ConcurrentDictionary<std::uint32_t, FileMetadata::SPtr>::SPtr dictionarySPtr = nullptr;
    status = ConcurrentDictionary<std::uint32_t, FileMetadata::SPtr>::Create(
        ConcurrentDictionary<std::uint32_t, FileMetadata::SPtr>::DefaultConcurrencyLevel,
        size,
        func,
        keyComparerSPtr,
        GetThisAllocator(),
        dictionarySPtr);
    SetConstructorStatus(status);

    tableSPtr_ = static_cast<IDictionary<std::uint32_t, FileMetadata::SPtr> *>(dictionarySPtr.RawPtr());
}

MetadataTable::~MetadataTable()
{
}

bool MetadataTable::Test_IsCheckpointLSNExpected = false;

ktl::StatusCode
MetadataTable::Create(
    /* [in] */ KAllocator& allocator,
    /* [out] */ MetadataTable::SPtr& result,
    /* [in] */ std::int64_t checkpointLSN)
{
    ktl::StatusCode status;
    SPtr output = _new(METADATATABLE_Tag, allocator) MetadataTable(32, checkpointLSN, MyHashFunction);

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

void MetadataTable::AddReference()
{
    auto refCount = ++referenceCount_;
    ASSERT_IFNOT(refCount >= 2, "Unbalanced AddRef-ReleaseRef detected!");
}

bool MetadataTable::TryAddReference()
{
    auto refCount = referenceCount_.load();
    while (refCount != 0)
    {
        if (referenceCount_.compare_exchange_weak(refCount, refCount + 1)) { return true; }
    }
    return false;
}

ktl::Awaitable<void> MetadataTable::ReleaseReferenceAsync()
{
    KShared$ApiEntry();

    auto refCount = --referenceCount_;
    ASSERT_IFNOT(refCount >= 0, "Unbalanced AddRef-ReleaseRef detected!");

    if (refCount == 0)
    {
       co_await CloseAsync();
    }
}

ktl::Awaitable<void> MetadataTable::CloseAsync()
{
    KShared$ApiEntry();

    try
    {
        if (!isClosed_)
        {
            if (tableSPtr_ != nullptr)
            {
                KSharedPtr<IEnumerator<KeyValuePair<std::uint32_t, FileMetadata::SPtr>>> tableEnumerator = tableSPtr_->GetEnumerator();
                while (tableEnumerator->MoveNext())
                {
                    KeyValuePair<std::uint32_t, FileMetadata::SPtr> entry = tableEnumerator->Current();
                    auto key = entry.Key;
                    FileMetadata::SPtr fileMetadata;
                    bool result = tableSPtr_->TryGetValue(key, fileMetadata);
                    KInvariant(result);
                    co_await fileMetadata->ReleaseReferenceAsync();
                }
            }

            isClosed_ = true;
        }
    }
    catch (ktl::Exception const & e)
    {
        // We are asserting here because this can be executed in a KTL Task in some cases
        KDynStringA stackString(this->GetThisAllocator());
        Diagnostics::GetExceptionStackTrace(e, stackString);
        ASSERT_IFNOT(
            false,
            "UnexpectedException: Message: {2} Code:{4}\nStack: {3}",
            L"MetadataTable.CloseAsync",
            ToStringLiteral(stackString),
            e.GetStatus());
    }
}

void MetadataTable::TestMarkAsClosed()
{
   isClosed_ = true;
}
