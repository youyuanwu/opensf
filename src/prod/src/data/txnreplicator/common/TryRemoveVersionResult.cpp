// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

#include "AllocationTags.h"
#include <ktl.h>
import opensf.ktl.tasks;
import opensf.fabrictypes;
#include "EnumerationCompletionResult.h"
#include "TryRemoveVersionResult.h"

import std;

using namespace TxnReplicator;

ktl::StatusCode TryRemoveVersionResult::Create(/* [in] */ bool canBeRemoved, /* [in] */ KAllocator& allocator, /* [out] */ SPtr& result) noexcept
{
    return Create(canBeRemoved, {}, {}, allocator, result);
}

ktl::StatusCode TryRemoveVersionResult::Create(/* [in] */ bool canBeRemoved, /* [in] */ Versions versions, /* [in] */ Notifications notifications,
                                       /* [in] */ KAllocator& allocator, /* [out] */ SPtr& result) noexcept
{
    result = _new(TRY_REMOVE_VERSION_RESULT_TAG, allocator) TryRemoveVersionResult(
        canBeRemoved, std::move(versions), std::move(notifications));
    return result ? STATUS_SUCCESS : STATUS_INSUFFICIENT_RESOURCES;
}

TryRemoveVersionResult::TryRemoveVersionResult(/* [in] */ bool canBeRemoved, /* [in] */ Versions versions, /* [in] */ Notifications notifications) noexcept
    : CanBeRemoved(canBeRemoved)
    , EnumerationSet(std::move(versions))
    , EnumerationCompletionNotifications(std::move(notifications))
{
}

TryRemoveVersionResult::~TryRemoveVersionResult() = default;

bool TryRemoveVersionResult::operator==(TryRemoveVersionResult const& other) const
{
    auto const& otherNotifications = other.EnumerationCompletionNotifications;
    return CanBeRemoved == other.CanBeRemoved && EnumerationSet == other.EnumerationSet &&
           EnumerationCompletionNotifications.size() == otherNotifications.size() &&
           std::ranges::all_of(EnumerationCompletionNotifications, [&](auto const& notification) {
               return otherNotifications.contains(notification);
           });
}
