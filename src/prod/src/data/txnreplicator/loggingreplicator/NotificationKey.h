// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        class NotificationKey
            : public KObject<NotificationKey>
            , public KShared<NotificationKey>
        {
            K_FORCE_SHARED(NotificationKey)

        public:
            static ktl::StatusCode Create(
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ std::int64_t visibilitySequencenNumber,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result) noexcept;

            static std::uint32_t GetHashCode(NotificationKey::SPtr const & notificationKey);

        public:
            /// <summary>
            /// State Provider Id of the state provider for whom the notification is registered.
            /// </summary>
            __declspec(property(get = get_StateProviderId)) std::int64_t StateProviderId;
            std::int64_t get_StateProviderId() const;

            /// <summary>
            /// Snapshot sequence number of the notification.
            /// </summary>
            __declspec(property(get = get_VisibilitySequenceNumber)) std::int64_t VisibilitySeqeuenceNumber;
            std::int64_t get_VisibilitySequenceNumber() const;

        public:
            NotificationKey(
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ std::int64_t visibilitySequencenNumber) noexcept;

        private:
            std::int64_t stateProviderId_;
            std::int64_t visibilitySequenceNumber_;
        };
    }
}
