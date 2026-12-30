// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <vector>

namespace Data
{
    namespace StateManager
    {
        // CheckpointFileBlocks stores the sizes of blocks of state provider metadata records.
        class CheckpointFileBlocks : 
            public KObject<CheckpointFileBlocks>,
            public KShared<CheckpointFileBlocks>
        {
            K_FORCE_SHARED(CheckpointFileBlocks)

        public:
            static ktl::StatusCode Create(
                /* [in] */ std::vector<std::uint32_t> recordBlockSizes,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr& result) noexcept;

            static SPtr Read(
                /* [in] */ Utilities::BinaryReader & reader,
                /* [in] */ Utilities::BlockHandle const & handle,
                /* [in] */ KAllocator & allocator);

        public:
            std::vector<std::uint32_t> const RecordBlockSizes;

        public:
            void Write(/* [in] */ Utilities::BinaryWriter & writer);

        private: // Constructor
            CheckpointFileBlocks(/* [in] */ std::vector<std::uint32_t> recordBlockSizes) noexcept;
        };
    }
}
