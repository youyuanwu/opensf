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

            static OperationData::SPtr Create(/* [in] */ KAllocator & allocator);

            static OperationData::CSPtr Create(
                /* [in] */ std::span<KBuffer::CSPtr const> buffers,
                /* [in] */ KAllocator & allocator);

            static OperationData::CSPtr Create(
                /* [in] */ OperationData const & operationData,
                /* [in] */ KAllocator & allocator);

            static OperationData::CSPtr Create(
                /* [in] */ OperationData const & operationData,
                /* [in] */ std::uint32_t startingIndex,
                /* [in] */ std::uint32_t count,
                /* [in] */ KAllocator & allocator);

            //
            // Helper method to serialize the contents of the 'toSerialize' parameter into
            // a 'serializedOutput' out parameter.
            //
            // The 'binaryWriter' is just a pooled binary writer to be used by the helper during the serialization process
            //
            static void Serialize(
                /* [in][out] */ Utilities::BinaryWriter & binaryWriter,
                /* [in][optional] */ OperationData const * const toSerialize,
                /* [out] */ OperationData & serializedOutput);

            //
            // Helper method to de-serialize the contents of the 'binaryReader' parameter into
            // an OperationData (return type)
            //
            static OperationData::CSPtr DeSerialize(
                /* [in] */ Utilities::BinaryReader & binaryReader,
                /* [in] */ KAllocator & allocator);
            //
            // Helper method to de-serialize the contents of the 'inputData' parameter into
            // an OperationData (return type)
            //
            // The index indicates the index into the 'inputData' at which de-serialization starts
            //
            static OperationData::CSPtr DeSerialize(
                /* [in] */ OperationData const & inputData,
                /* [in][out] */ int & index,
                /* [in] */ KAllocator & allocator);

            static KBuffer::CSPtr IncrementIndexAndGetBuffer(
                /* [in] */ OperationData const & operation,
                /* [in][out] */ int & index);

            static std::int64_t GetOperationSize(
                /* [in] */ OperationData const & operation);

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
            void Append(/* [in] */ KBuffer const & buffer);

            // 
            // Adds all the buffers in the incoming operation data to the end of the buffers
            //
            void Append(/* [in] */ OperationData const & operationData);

            // 
            // Inserts at the beginning
            //
            void InsertAt0(/* [in] */ KBuffer const & buffer);

            bool Test_Equals(/* [in] */ OperationData const & other) const;

        private:

            static KBuffer::CSPtr DeSerializeBytes(
                /* [in] */ Utilities::BinaryReader & binaryReader,
                /* [in] */ KAllocator & allocator);

            static KBuffer::CSPtr DeSerializeBytes(
                /* [in] */ OperationData const & inputData,
                /* [in][out] */ int & index,
                /* [in] */ KAllocator & allocator);

            std::vector<KBuffer::CSPtr> buffers_;
        };
    }
}
