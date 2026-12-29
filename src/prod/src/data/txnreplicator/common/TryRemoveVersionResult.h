// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

#pragma once

#include <unordered_set>

namespace TxnReplicator
{
    class TryRemoveVersionResult final
        : public KObject<TryRemoveVersionResult>
        , public KShared<TryRemoveVersionResult>
    {
        K_FORCE_SHARED(TryRemoveVersionResult)

        struct VersionHash
        {
            size_t operator()(FABRIC_SEQUENCE_NUMBER version) const { return K_DefaultHashFunction(version); }
        };

        struct NotificationHash
        {
            size_t operator()(EnumerationCompletionResult::SPtr const& value) const { return value->GetHashCode(); }
        };

        struct NotificationEqual
        {
            bool operator()(EnumerationCompletionResult::SPtr const& a, EnumerationCompletionResult::SPtr const& b) const
            {
                return a->VisibilitySequenceNumber == b->VisibilitySequenceNumber;
            }
        };

    public:
        using Versions = std::unordered_set<FABRIC_SEQUENCE_NUMBER, VersionHash>;
        using Notifications = std::unordered_set<EnumerationCompletionResult::SPtr, NotificationHash, NotificationEqual>;

        static ktl::StatusCode Create(bool canBeRemoved, KAllocator& allocator, SPtr& result) noexcept;
        static ktl::StatusCode Create(bool canBeRemoved, Versions versions, Notifications notifications,
                               KAllocator& allocator, SPtr& result) noexcept;

        bool const CanBeRemoved;
        Versions const EnumerationSet;
        Notifications const EnumerationCompletionNotifications;

        bool operator==(TryRemoveVersionResult const& other) const;

    private:
        TryRemoveVersionResult(bool canBeRemoved, Versions versions, Notifications notifications) noexcept;
    };
}
