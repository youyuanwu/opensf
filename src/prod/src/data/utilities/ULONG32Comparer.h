// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define LONG_COMPARER_TAG 'moCL'

namespace Data
{
    namespace Utilities
    {
        class ULONG32Comparer 
        : public IComparer<std::uint32_t>
        , public KObject<ULONG32Comparer>
        , public KShared<ULONG32Comparer>
        {
            K_FORCE_SHARED(ULONG32Comparer)
            K_SHARED_INTERFACE_IMP(IComparer)

        public:
            static ktl::StatusCode Create(
                /* [in] */ KAllocator & allocator,
                /* [out] */ ULONG32Comparer::SPtr & result);

            int Compare(/* [in] */ const std::uint32_t& x, /* [in] */ const std::uint32_t& y) const override;

            static std::uint32_t HashFunction(/* [in] */ const std::uint32_t& key);
        };
    }
}
