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
        //
        // An abstraction for an iterator over SerializableMetadata read from checkpoint file
        //
        class CheckpointFileAsyncEnumerator final
            : public KObject<CheckpointFileAsyncEnumerator>
            , public KShared<CheckpointFileAsyncEnumerator>
            , public Utilities::IAsyncEnumeratorNoExcept<SerializableMetadata::CSPtr>
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::SM>
        {
            K_FORCE_SHARED(CheckpointFileAsyncEnumerator);
            K_SHARED_INTERFACE_IMP(IDisposable);
            K_SHARED_INTERFACE_IMP(IAsyncEnumeratorNoExcept);

            // Use friend class to test the private function ReadMetadata and WriteMetadata
            friend class TestCheckpointFileReadWrite;
            friend class SerializableMetadataEnumerator;

        public: // Statics
            static ktl::StatusCode Create(
                Data::Utilities::PartitionedReplicaId const & traceId,
                KWString const & fileName,
                CheckpointFileBlocks const & blocks,
                CheckpointFileProperties const & properties,
                KAllocator & allocator,
                SPtr & result) noexcept;

            static ktl::StatusCode ReadMetadata(
                Data::Utilities::PartitionedReplicaId const & traceId,
                Utilities::BinaryReader & reader,
                KAllocator & allocator,
                SerializableMetadata::CSPtr & result) noexcept;

            static ktl::StatusCode CheckpointFileAsyncEnumerator::DeSerialize(
                Data::Utilities::BinaryReader & binaryReader,
                KAllocator & allocator,
                Data::Utilities::OperationData::CSPtr & result) noexcept;

        public: // IAsyncEnumerator
            ktl::Awaitable<ktl::StatusCode> GetNextAsync(
                ktl::CancellationToken const & cancellationToken,
                SerializableMetadata::CSPtr & result) noexcept;

            ktl::StatusCode Reset() noexcept;

        public: // IDisposable
            void Dispose();

        public:
            ktl::Awaitable<void> CloseAsync();

        private:
            ktl::Awaitable<ktl::StatusCode> ReadBlockAsync() noexcept;

        private: // Constructor
            CheckpointFileAsyncEnumerator(
                Data::Utilities::PartitionedReplicaId const & traceId,
                KWString const & fileName,
                CheckpointFileBlocks const & blocks,
                CheckpointFileProperties const & properties) noexcept;

        private: // Static constants
            static const std::int64_t BlockSizeSectionSize;
            static const std::int64_t CheckSumSectionSize;
            static const std::uint32_t DesiredBlockSize;

        private: // Initializer list initialized constants.
            const KWString fileName_;
            const CheckpointFileProperties::CSPtr propertiesCSPtr_;

        private: // Default initialized values
            std::int32_t currentIndex_ = -1;
            
            // BlockIndex used to track metadata blocks.
            std::uint32_t blockIndex_ = 0;

            bool isDisposed_ = false;

        private: // Constructor initialized
            std::vector<SerializableMetadata::CSPtr> currentMetadata_;
            CheckpointFileBlocks::CSPtr const blocks_;

        private:
            KBlockFile::SPtr fileSPtr_;
            ktl::io::KFileStream::SPtr fileStreamSPtr_;
        };
    }
}
