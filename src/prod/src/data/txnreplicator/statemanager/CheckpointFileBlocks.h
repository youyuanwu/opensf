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
            static NTSTATUS Create(
                std::vector<ULONG32> recordBlockSizes,
                __in KAllocator & allocator,
                __out SPtr& result) noexcept;

            static SPtr Read(
                __in Utilities::BinaryReader & reader, 
                __in Utilities::BlockHandle const & handle, 
                __in KAllocator & allocator);

        public:
            std::vector<ULONG32> const RecordBlockSizes;

        public:
            void Write(__in Utilities::BinaryWriter & writer);

        private: // Constructor
            CheckpointFileBlocks(std::vector<ULONG32> recordBlockSizes) noexcept;
        };
    }
}
