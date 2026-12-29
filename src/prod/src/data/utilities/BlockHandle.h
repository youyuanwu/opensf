// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace Utilities
    {
        // Member variable Offset_ and Size_ must be bigger or euqal than 0
        // An SST file is made up multiple blocks.BlockHandle is a pointer to a block.
        // It contains two values, offset and size. Offset presents where the block begins and Size is the block size.
        class BlockHandle : 
            public KObject<BlockHandle>, 
            public KShared<BlockHandle>
        {

            K_FORCE_SHARED(BlockHandle)

        public:

            static ktl::StatusCode Create(
                std::uint64_t Offset,
                std::uint64_t Size,
                KAllocator & allocator,
                BlockHandle::SPtr& result) noexcept;

            static std::uint32_t SerializedSize();

            static BlockHandle::SPtr Read(
                BinaryReader & binaryReader,
                KAllocator & allocator);

            BlockHandle(
                std::uint64_t Offset,
                std::uint64_t Size);

            __declspec(property(get = get_Offset)) std::uint64_t Offset;
            std::uint64_t get_Offset() const { return Offset_; }

            __declspec(property(get = get_Size)) std::uint64_t Size;
            std::uint64_t get_Size() const { return Size_; }

            std::uint64_t EndOffset() const;

            void Write(BinaryWriter & binaryWriter);

        private:
            // Gets the offset of this block within the stream.
            std::uint64_t const Offset_;

            // Gets the size of this block within the stream.
            std::uint64_t const Size_;
        };
    }
}
