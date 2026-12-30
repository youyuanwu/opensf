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
        class LongComparer 
        : public KObject<LongComparer>
        , public KShared<LongComparer>
        , public IComparer<std::int64_t>
        {
            K_FORCE_SHARED(LongComparer)
            K_SHARED_INTERFACE_IMP(IComparer)

        public:
            static ktl::StatusCode Create(
                /* [in] */ KAllocator & allocator,
                /* [out] */ LongComparer::SPtr & result);

            int Compare(/* [in] */ const std::int64_t& x, /* [in] */ const std::int64_t& y) const override;
        };
    }
}
