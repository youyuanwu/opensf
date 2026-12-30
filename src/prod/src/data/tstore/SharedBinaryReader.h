// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace TStore
    {
        class SharedBinaryReader :
            public KShared<SharedBinaryReader>,
            public BinaryReader
        {
            K_FORCE_SHARED(SharedBinaryReader)

        public:
            static ktl::StatusCode
                Create(
                    /* [in] */ KAllocator& Allocator,
                    /* [in] */ KBuffer& buffer,
                    /* [out] */ SharedBinaryReader::SPtr& Result);

        private:
            SharedBinaryReader(/* [in] */ KBuffer& buffer);
        };
    }
}

