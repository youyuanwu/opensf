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
                KAllocator & allocator,
                SPtr & result);

            static bool Equals(KBuffer::SPtr & one, KBuffer::SPtr & two);
            static std::uint32_t Hash(KBuffer::SPtr const & key);
            static int CompareBuffers(const KBuffer::SPtr& x, const KBuffer::SPtr& y);

            int Compare(const KBuffer::SPtr& x, const KBuffer::SPtr& y) const override;
        };
    }
}
