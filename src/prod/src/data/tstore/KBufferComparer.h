// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define KBUFFER_COMPARER_TAG 'moCB'

namespace Data
{
    namespace TStore
    {
        class KBufferComparer
            : public IComparer<KBuffer::SPtr>
            , public KObject<KBufferComparer>
            , public KShared<KBufferComparer>
        {
            K_FORCE_SHARED(KBufferComparer)
                K_SHARED_INTERFACE_IMP(IComparer)

        public:
            static ktl::StatusCode Create(
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result);

            static bool Equals(/* [in] */ KBuffer::SPtr & one, /* [in] */ KBuffer::SPtr & two);
            static std::uint32_t Hash(/* [in] */ KBuffer::SPtr const & key);
            static int CompareBuffers(/* [in] */ const KBuffer::SPtr& x, /* [in] */ const KBuffer::SPtr& y);

            int Compare(/* [in] */ const KBuffer::SPtr& x, /* [in] */ const KBuffer::SPtr& y) const override;
        };
    }
}
