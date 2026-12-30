// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    class EnumerationCompletionResult final
        : public KObject<EnumerationCompletionResult>
        , public KShared<EnumerationCompletionResult>
    {
        K_FORCE_SHARED(EnumerationCompletionResult)

    public:
        static ktl::StatusCode Create(
            /* [in] */ FABRIC_SEQUENCE_NUMBER visibilitySequenceNumber,
            /* [in] */ ktl::AwaitableCompletionSource<std::int64_t> & notificationAcs,
            /* [in] */ KAllocator & allocator,
            /* [out] */ SPtr & result) noexcept;

        __declspec(property(get = get_VisibilitySequenceNumber)) FABRIC_SEQUENCE_NUMBER VisibilitySequenceNumber;
        FABRIC_SEQUENCE_NUMBER get_VisibilitySequenceNumber() const;

        __declspec(property(get = get_Notification)) ktl::Awaitable<std::int64_t> Notification;
        ktl::Awaitable<std::int64_t> get_Notification() const;

        __declspec(property(get = get_IsNotificationCompleted)) bool IsNotificationCompleted;
        bool get_IsNotificationCompleted() const;

        std::uint32_t GetHashCode() noexcept;

        bool operator==(EnumerationCompletionResult &) const;

    private:
        NOFAIL EnumerationCompletionResult(
            /* [in] */ FABRIC_SEQUENCE_NUMBER visibilitySequenceNumber,
            /* [in] */ ktl::AwaitableCompletionSource<std::int64_t> & notificationAcs) noexcept;

        FABRIC_SEQUENCE_NUMBER visibilitySequenceNumber_;
        ktl::AwaitableCompletionSource<std::int64_t>::SPtr notificationAcsSPtr_;
    };
}
