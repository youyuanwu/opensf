// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

#include "AllocationTags.h"
#include <ktl.h>
#include <KTpl.h>
import opensf.fabrictypes;
#include "EnumerationCompletionResult.h"
#include "TryRemoveVersionResult.h"

import std;

using namespace TxnReplicator;

ktl::StatusCode TryRemoveVersionResult::Create(bool canBeRemoved, KAllocator& allocator, SPtr& result) noexcept
{
    return Create(canBeRemoved, {}, {}, allocator, result);
}

ktl::StatusCode TryRemoveVersionResult::Create(bool canBeRemoved, Versions versions, Notifications notifications,
                                       KAllocator& allocator, SPtr& result) noexcept
{
    result = _new(TRY_REMOVE_VERSION_RESULT_TAG, allocator) TryRemoveVersionResult(
        canBeRemoved, std::move(versions), std::move(notifications));
    return result ? STATUS_SUCCESS : STATUS_INSUFFICIENT_RESOURCES;
}

TryRemoveVersionResult::TryRemoveVersionResult(bool canBeRemoved, Versions versions, Notifications notifications) noexcept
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
