// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define STORE_COPY_STREAM_TAG 'ssCP'

namespace Data
{
    namespace TStore
    {
        class StoreCopyStream
            : public TxnReplicator::OperationDataStream
        {
            K_FORCE_SHARED(StoreCopyStream)

        public:
            static std::uint32_t CopyChunkSize; // Exposed for testing, normally 500KB

            static ktl::StatusCode Create(
                IStoreCopyProvider & copyProvider,
                StoreTraceComponent & traceComponent,
                KAllocator & allocator,
                StorePerformanceCountersSPtr & perfCounters,
                SPtr & result);


            ktl::Awaitable<ktl::StatusCode> GetNextAsync(
                ktl::CancellationToken const & cancellationToken,
                OperationData::CSPtr & result) noexcept override;
            ktl::Awaitable<void> CloseAsync();
            void Dispose() override;
        private:
            class CopyStage
            {
            public:
                enum Enum : unsigned char
                {
                    // Indicates the copy protocol version will be sent
                    Version = 0,

                    // Indicates the metadata table bytes will be sent
                    MetadataTable = 1,

                    // Indicates key file
                    KeyFile = 2,

                    // Indicates value file
                    ValueFile = 3,

                    // Indicates the copy "completed" marker will be sent
                    Complete = 4,

                    // Indicates no more copy data needs to be sent
                    None = 5
                };
            };


        private:
            ktl::Awaitable<OperationData::CSPtr> OnCopyStageVersionAsync();
            ktl::Awaitable<OperationData::CSPtr> OnCopyStageMetadataTableAsync();
            ktl::Awaitable<OperationData::CSPtr> OnCopyStageKeyFileAsync();
            ktl::Awaitable<OperationData::CSPtr> OnCopyStageValueFileAsync();
            ktl::Awaitable<OperationData::CSPtr> OnCopyStageCompleteAsync();
            
            KString::SPtr CombineWithWorkingDirectoryPath(KStringView & filename);
            KString::SPtr GetKeyCheckpointFilePath(KStringView & filename);
            KString::SPtr GetValueCheckpointFilePath(KStringView & filename);

            ktl::Awaitable<KBlockFile::SPtr> OpenFileAsync(KStringView & filename);
            ktl::Awaitable<OperationData::CSPtr> CreateCheckpointFileChunkOperationData(
                KStringView & filename,
                unsigned char startMarker,
                unsigned char writeMarker,
                unsigned char endMarker,
                bool & completed);

            void TraceException(KStringView const & methodName, ktl::Exception const & exception);

            StoreCopyStream(
                IStoreCopyProvider & copyProvider,
                StoreTraceComponent & traceComponent,
                StorePerformanceCountersSPtr & perfCounters);

            IStoreCopyProvider::SPtr copyProviderSPtr_;
            CopyStage::Enum copyStage_;
            MetadataTable::SPtr snapshotOfMetadataTableSPtr_;
            IEnumerator<KeyValuePair<std::uint32_t, FileMetadata::SPtr>>::SPtr snapshotOfMetadataTableEnumeratorSPtr_;
            ktl::io::KFileStream::SPtr currentFileStreamSPtr_;
            KBlockFile::SPtr currentFileSPtr_;
            KBuffer::SPtr copyDataBufferSPtr_;
            bool isClosed_;

            StoreTraceComponent::SPtr traceComponent_;
            CopyPerformanceCounterWriter perfCounterWriter_;
        };
    }
}
