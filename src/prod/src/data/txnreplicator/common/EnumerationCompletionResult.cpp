// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include <ktl.h>
import opensf.ktl.tasks;
import opensf.fabrictypes;
#include "EnumerationCompletionResult.h"

import std;

using namespace TxnReplicator;

ktl::StatusCode EnumerationCompletionResult::Create(
    /* [in] */ FABRIC_SEQUENCE_NUMBER visibilitySequenceNumber,
    /* [in] */ ktl::AwaitableCompletionSource<std::int64_t> & notificationAcs,
    /* [in] */ KAllocator & allocator,
    /* [out] */ SPtr & result) noexcept
{
    result = _new(ENUMERATION_COMPLETION_RESULT_TAG, allocator) EnumerationCompletionResult(visibilitySequenceNumber, notificationAcs);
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

FABRIC_SEQUENCE_NUMBER EnumerationCompletionResult::get_VisibilitySequenceNumber() const
{
    return visibilitySequenceNumber_;
}

ktl::Awaitable<std::int64_t> EnumerationCompletionResult::get_Notification() const
{
    return notificationAcsSPtr_->GetAwaitable();
}

bool EnumerationCompletionResult::get_IsNotificationCompleted() const
{
    return notificationAcsSPtr_->IsCompleted();
}

std::uint32_t EnumerationCompletionResult::GetHashCode() noexcept
{
    return static_cast<std::uint32_t>(visibilitySequenceNumber_);
}

bool EnumerationCompletionResult::operator==(
    /* [in] */ EnumerationCompletionResult& other) const
{
    if (visibilitySequenceNumber_ != other.VisibilitySequenceNumber)
    {
        return false;
    }

    return true;
}

EnumerationCompletionResult::EnumerationCompletionResult(
    /* [in] */ FABRIC_SEQUENCE_NUMBER visibilitySequenceNumber,
    /* [in] */ ktl::AwaitableCompletionSource<std::int64_t> & notificationAcs) noexcept
    : KObject<EnumerationCompletionResult>()
    , KShared<EnumerationCompletionResult>()
    , visibilitySequenceNumber_(visibilitySequenceNumber)
    , notificationAcsSPtr_(&notificationAcs)
{
}

EnumerationCompletionResult::EnumerationCompletionResult()
    : KObject<EnumerationCompletionResult>()
    , KShared<EnumerationCompletionResult>()
    , visibilitySequenceNumber_(FABRIC_INVALID_SEQUENCE_NUMBER)
    , notificationAcsSPtr_(nullptr)
{
}

EnumerationCompletionResult::~EnumerationCompletionResult()
{
}
