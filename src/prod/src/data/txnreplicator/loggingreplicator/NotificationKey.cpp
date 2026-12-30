// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <ktl.h>
#include "AllocationTags.h"
#include "NotificationKey.h"

import std;

using namespace Data::LoggingReplicator;

ktl::StatusCode NotificationKey::Create(
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ std::int64_t visibilitySequencenNumber,
    /* [in] */ KAllocator& allocator,
    /* [out] */ SPtr& result) noexcept
{
    result = _new(NOTIFICATION_KEY_TAG, allocator) NotificationKey(stateProviderId, visibilitySequencenNumber);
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

std::uint32_t NotificationKey::GetHashCode(NotificationKey::SPtr const& notificationKey)
{
    return static_cast<std::uint32_t>(notificationKey->StateProviderId ^ notificationKey->VisibilitySeqeuenceNumber);
}

std::int64_t NotificationKey::get_StateProviderId() const
{
    return stateProviderId_;
}

std::int64_t NotificationKey::get_VisibilitySequenceNumber() const
{
    return visibilitySequenceNumber_;
}

NotificationKey::NotificationKey(
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ std::int64_t visibilitySequencenNumber) noexcept
    : stateProviderId_(stateProviderId)
    , visibilitySequenceNumber_(visibilitySequencenNumber)
{
}

NotificationKey::~NotificationKey()
{
}

