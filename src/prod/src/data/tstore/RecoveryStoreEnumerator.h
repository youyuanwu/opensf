// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define RECOVERYSTOREENUM_TAG 'mnER'

namespace Data
{
    namespace TStore
    {
        template<typename TKey, typename TValue>
        class RecoveryStoreEnumerator : public IEnumerator<KeyValuePair<TKey, KSharedPtr<VersionedItem<TValue>>>>
        {
            K_FORCE_SHARED(RecoveryStoreEnumerator)

        public:
            static ktl::StatusCode Create(
                /* [in] */ KSharedPtr<KSharedArray<KeyValuePair<TKey, KSharedPtr<VersionedItem<TValue>>>>> & recoveryStoreComponent,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result)
            {
                ktl::StatusCode status;
                SPtr output = _new(RECOVERYSTOREENUM_TAG, allocator) RecoveryStoreEnumerator(recoveryStoreComponent);

                if (!output)
                {
                    status = STATUS_INSUFFICIENT_RESOURCES;
                    return status;
                }

                status = output->Status();
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                result = std::move(output);
                return STATUS_SUCCESS;
            }

        public:
            KeyValuePair<TKey, KSharedPtr<VersionedItem<TValue>>> Current()
            {
                ASSERT_IFNOT(currentIndex_ >= 0, "current index must be non-negative");
                return (*componentSPtr_)[currentIndex_];
            }

            bool MoveNext()
            {
                currentIndex_++;
                ASSERT_IFNOT(currentIndex_ >= 0, "current index must be non-negative");
                auto index = static_cast<std::uint32_t>(currentIndex_);
                return index < componentSPtr_->Count();
            }

        private:
            std::int32_t currentIndex_;
            KSharedPtr<KSharedArray<KeyValuePair<TKey, KSharedPtr<VersionedItem<TValue>>>>> componentSPtr_;
            NOFAIL RecoveryStoreEnumerator(/* [in] */ KSharedPtr<KSharedArray<KeyValuePair<TKey, KSharedPtr<VersionedItem<TValue>>>>> & recoveryStoreComponent);
        };

        template <typename TKey, typename TValue>
        RecoveryStoreEnumerator<TKey, TValue>::RecoveryStoreEnumerator(/* [in] */ KSharedPtr<KSharedArray<KeyValuePair<TKey, KSharedPtr<VersionedItem<TValue>>>>> & recoveryStoreComponent)
            : componentSPtr_(recoveryStoreComponent)
        {
            currentIndex_ = -1;
        }

        template <typename TKey, typename TValue>
        RecoveryStoreEnumerator<TKey, TValue>::~RecoveryStoreEnumerator()
        {
        }
    }
}
