// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    template <typename TKey, typename TValue>
    class IDictionary : public KObject<IDictionary<TKey, TValue>>, public KShared<IDictionary<TKey, TValue>>
    {
        K_FORCE_SHARED_WITH_INHERITANCE(IDictionary)

    public:
        __declspec(property(get = get_Count)) std::uint32_t Count;
        virtual std::uint32_t get_Count() const = 0;

        virtual void Add(/* [in] */ const TKey&, /* [in] */ const TValue&) = 0;
        virtual void Clear() = 0;
        virtual bool ContainsKey(/* [in] */ const TKey&) const = 0;
        virtual KSharedPtr<IEnumerator<KeyValuePair<TKey, TValue>>> GetEnumerator() const = 0;
        virtual bool Remove(/* [in] */ const TKey&) = 0;
        virtual bool TryGetValue(/* [in] */ const TKey&, /* [out] */ TValue& value) const = 0;
    };

    template <typename TKey, typename TValue>
    IDictionary<TKey, TValue>::IDictionary()
    {
    }

    template <typename TKey, typename TValue>
    IDictionary<TKey, TValue>::~IDictionary()
    {
    }
}
