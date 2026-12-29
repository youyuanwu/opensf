// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <span>
#include <vector>

namespace Data
{
    namespace Utilities
    {
        //
        // Represents the data for a transaction/atomic operation metadata/undo/redo
        // It is a wrapper over an array of user buffers
        //
        class OperationData 
            : public KObject<OperationData>
            , public KShared<OperationData>
        {
            K_FORCE_SHARED_WITH_INHERITANCE(OperationData)

        public:

            static OperationData::SPtr Create(KAllocator & allocator);

            static OperationData::CSPtr Create(
                std::span<KBuffer::CSPtr const> buffers,
                KAllocator & allocator);

            static OperationData::CSPtr Create(
                OperationData const & operationData,
                KAllocator & allocator);

            static OperationData::CSPtr Create(
                OperationData const & operationData,
                std::uint32_t startingIndex,
                std::uint32_t count,
                KAllocator & allocator);

            //
            // Helper method to serialize the contents of the 'toSerialize' parameter into
            // a 'serializedOutput' out parameter.
            //
            // The 'binaryWriter' is just a pooled binary writer to be used by the helper during the serialization process
            //
            static void Serialize(
                Utilities::BinaryWriter & binaryWriter,
                OperationData const * const toSerialize,
                OperationData & serializedOutput);

            //
            // Helper method to de-serialize the contents of the 'binaryReader' parameter into
            // an OperationData (return type)
            //
            static OperationData::CSPtr DeSerialize(
                Utilities::BinaryReader & binaryReader,
                KAllocator & allocator);
            //
            // Helper method to de-serialize the contents of the 'inputData' parameter into
            // an OperationData (return type)
            //
            // The index indicates the index into the 'inputData' at which de-serialization starts
            //
            static OperationData::CSPtr DeSerialize(
                OperationData const & inputData,
                int & index,
                KAllocator & allocator);

            static KBuffer::CSPtr IncrementIndexAndGetBuffer(
                OperationData const & operation,
                int & index);

            static std::int64_t GetOperationSize(
                OperationData const & operation);

            __declspec(property(get = get_BufferCount)) std::uint32_t BufferCount;
            std::uint32_t const get_BufferCount() const
            {
                return static_cast<std::uint32_t>(buffers_.size());
            }

            KBuffer::CSPtr const& operator[](std::uint32_t i) const
            {
                KInvariant(i < buffers_.size());
                return buffers_[i];
            }
            
            // 
            // Adds to the end of the buffers
            //
            void Append(KBuffer const & buffer);

            // 
            // Adds all the buffers in the incoming operation data to the end of the buffers
            //
            void Append(OperationData const & operationData);

            // 
            // Inserts at the beginning
            //
            void InsertAt0(KBuffer const & buffer);

            bool Test_Equals(OperationData const & other) const;

        private:

            static KBuffer::CSPtr DeSerializeBytes(
                Utilities::BinaryReader & binaryReader,
                KAllocator & allocator);

            static KBuffer::CSPtr DeSerializeBytes(
                OperationData const & inputData,
                int & index,
                KAllocator & allocator);

            std::vector<KBuffer::CSPtr> buffers_;
        };
    }
}
