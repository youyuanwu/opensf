// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define KEYDATA_TAG 'tdYK'

namespace Data
{
    using namespace Data::TStore;

    namespace TStore
    {
        template<typename TKey, typename TValue>
        struct KeyData : public KObject<KeyData<TKey, TValue>>, public KShared<KeyData<TKey, TValue>>
        {
            K_FORCE_SHARED(KeyData)
        

        public:

            static ktl::StatusCode
                Create(
                    /* [in] */ TKey& key,
                    /* [in] */ VersionedItem<TValue>& versionedItem,
                    /* [in] */ std::uint64_t logicalTimeStamp,
                    /* [in] */ std::int64_t keySize,
                    /* [in] */ KAllocator& allocator,
                    /* [out] */ SPtr& result)
            {
                ktl::StatusCode status;
                SPtr output = _new(KEYDATA_TAG, allocator) KeyData(key, versionedItem, logicalTimeStamp, keySize);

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

            __declspec(property(get = get_Key)) TKey Key;
            TKey get_Key() const
            {
                return key_;
            }


            __declspec(property(get = get_Value)) KSharedPtr<VersionedItem<TValue>> Value;
            KSharedPtr<VersionedItem<TValue>> get_Value() const
            {
                return versionedItem_;
            }


            __declspec(property(get = get_LogicalTimeStamp)) std::uint64_t LogicalTimeStamp;
            std::uint64_t get_LogicalTimeStamp() const
            {
                return logicalTimeStamp_;
            }

            __declspec(property(get = get_KeySize)) std::int64_t KeySize;
            std::int64_t get_KeySize() const
            {
                return keySize_;
            }

        private:
            TKey key_;
            KSharedPtr<VersionedItem<TValue>> versionedItem_;
            std::uint64_t logicalTimeStamp_;
            std::int64_t keySize_;

            KeyData(
                /* [in] */ TKey& key,
                /* [in] */ VersionedItem<TValue>& versionedItem,
                /* [in] */ std::uint64_t logicalTimeStamp,
                /* [in] */ std::int64_t keySize)
                : key_(key),
                versionedItem_(&versionedItem),
                logicalTimeStamp_(logicalTimeStamp),
                keySize_(keySize)
            {
            }

        };

        template <typename TKey, typename TValue>
        KeyData<TKey, TValue>::KeyData()
        {
        }

        template <typename TKey, typename TValue>
        KeyData<TKey, TValue>::~KeyData()
        {
        }
    }
}
