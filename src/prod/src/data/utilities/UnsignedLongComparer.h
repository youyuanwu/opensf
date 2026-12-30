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
        class UnsignedLongComparer 
        : public KObject<UnsignedLongComparer>
        , public KShared<UnsignedLongComparer>
        , public IComparer<std::uint64_t>
        {
            K_FORCE_SHARED(UnsignedLongComparer)
            K_SHARED_INTERFACE_IMP(IComparer)

        public:
            static ktl::StatusCode Create(
                /* [in] */ KAllocator & allocator,
                /* [out] */ UnsignedLongComparer::SPtr & result);

            int Compare(/* [in] */ const std::uint64_t& x, /* [in] */ const std::uint64_t& y) const override;
        };
    }
}
