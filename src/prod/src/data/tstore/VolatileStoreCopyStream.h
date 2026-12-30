// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define VOLATILE_STORE_COPY_STREAM_TAG 'scSV'

namespace Data
{
    namespace TStore
    {
        class VolatileCopyStage
        {
        public:
            enum Enum : unsigned char
            {
                // Indicates the copy protocol version will be sent
                Version = 0,

                // Indicates that metadata will be sent
                Metadata = 1,

                // Indicates that data will be sent
                Data = 2,

                // Indicates the copy "completed" marker will be sent
                Complete = 3,

                // Indicates no more copy data needs to be sent
                None = 4
            };
        };

        template<typename TKey, typename TValue>
        class VolatileStoreCopyStream
            : public TxnReplicator::OperationDataStream
        {
            K_FORCE_SHARED(VolatileStoreCopyStream)

        public:
            // TODO: make configurable
            static const std::uint32_t CopyChunkSize = 512  * 1024; // Exposed for testing, normally 500 KB
            static const std::uint32_t MetadataSizeBytes = 18;

            static ktl::StatusCode Create(
                /* [in] */ Data::TStore::ConsolidationManager<TKey, TValue> & consolidationManager,
                /* [in] */ IComparer<TKey> & keyComparer,
                /* [in] */ Data::StateManager::IStateSerializer<TKey> & keySerializer,
                /* [in] */ Data::StateManager::IStateSerializer<TValue> & valueSerializer,
                /* [in] */ StoreTraceComponent & traceComponent,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result)
            {
                ktl::StatusCode status;
                SPtr output = _new(VOLATILE_STORE_COPY_STREAM_TAG, allocator) VolatileStoreCopyStream(
                    consolidationManager,
                    keyComparer,
                    keySerializer,
                    valueSerializer,
                    traceComponent);

                if (!output)
                {
                    return STATUS_INSUFFICIENT_RESOURCES;
                }

                status = output->Status();
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                result = std::move(output);
                return status;
            }
            
            ktl::Awaitable<ktl::StatusCode> GetNextAsync(
                /* [in] */ ktl::CancellationToken const &,
                /* [out] */ OperationData::CSPtr & result) noexcept override
            {
                result = nullptr;
                ktl::StatusCode status = STATUS_SUCCESS;

                try
                {
                    switch (copyStage_)
                    {
                    case VolatileCopyStage::Version:
                    {
                        result = OnCopyStageVersion();
                        break;
                    }
                    case VolatileCopyStage::Metadata:
                    {
                        result = OnCopyStageMetadata();
                        break;
                    }
                    case VolatileCopyStage::Data:
                    {
                        result = OnCopyStageData();
                        break;
                    }
                    case VolatileCopyStage::Complete:
                    {
                        result = OnCopyStageComplete();
                        break;
                    }
                    }
                }
                catch (ktl::Exception const & e)
                {
                    status = e.GetStatus();
                }

                co_return status;
            }
            void Dispose() override
            {
            }

        private:
            OperationData::CSPtr OnCopyStageVersion()
            {
                // Next copy stage
                copyStage_ = VolatileCopyStage::Metadata;

                BinaryWriter writer(this->GetThisAllocator());
                
                std::uint32_t CopyProtocolVersion = 2; // TODO: make constant
                unsigned char CopyOperationVersion = VolatileStoreCopyOperation::Version;

                writer.Write(CopyProtocolVersion);
                writer.Write(CopyOperationVersion);


                OperationData::SPtr resultSPtr = OperationData::Create(this->GetThisAllocator());
                resultSPtr->Append(*writer.GetBuffer(0));

                StoreEventSource::Events->VolatileStoreCopyStreamStageVersion(
                    traceComponent_->PartitionId, traceComponent_->TraceTag,
                    CopyProtocolVersion,
                    writer.Position);

                OperationData::CSPtr resultCSPtr = resultSPtr.RawPtr();
                return resultCSPtr;
            }

            OperationData::CSPtr OnCopyStageMetadata()
            {
                // TODO: Trace

                // Next copy stage
                bool hasNext = consolidatedStateEnumeratorSPtr_->MoveNext();
                if (hasNext)
                {
                    copyStage_ = VolatileCopyStage::Data;
                }
                else
                {
                    copyStage_ = VolatileCopyStage::Complete;
                }

                BinaryWriter writer(this->GetThisAllocator());
                
                unsigned char CopyOperationMetadata = VolatileStoreCopyOperation::Metadata;

                writer.Write(MetadataSizeBytes);
                writer.Write(CopyOperationMetadata);

                // Workaround for Linux compiler
                std::uint32_t metadataSize = MetadataSizeBytes;

                StoreEventSource::Events->VolatileStoreCopyStreamStageMetadata(
                    traceComponent_->PartitionId, traceComponent_->TraceTag,
                    metadataSize,
                    writer.Position);

                OperationData::SPtr resultSPtr = OperationData::Create(this->GetThisAllocator());
                resultSPtr->Append(*writer.GetBuffer(0));

                OperationData::CSPtr resultCSPtr = resultSPtr.RawPtr();
                return resultCSPtr;
            }

            OperationData::CSPtr OnCopyStageData()
            {
                std::int64_t chunkCount = 0;

                BinaryWriter keyMemoryBuffer(this->GetThisAllocator());
                BinaryWriter valueMemoryBuffer(this->GetThisAllocator());

                bool hasNext = true;
                std::uint32_t totalSize = keyMemoryBuffer.Position + valueMemoryBuffer.Position;

                while (hasNext && totalSize < CopyChunkSize)
                {
                    auto item = consolidatedStateEnumeratorSPtr_->Current();

                    if (item.Value->GetRecordKind() != RecordKind::DeletedVersion)
                    {
                        this->WriteValue(valueMemoryBuffer, *item.Value);
                        this->WriteKey(keyMemoryBuffer, item);

                        chunkCount++;
                        count_++;
                    }

                    totalSize = keyMemoryBuffer.Position + valueMemoryBuffer.Position;

                    // Advance to the next unique key (i.e. skip duplicate keys with smaller LSNs)
                    while (true)
                    {
                        hasNext = consolidatedStateEnumeratorSPtr_->MoveNext();

                        if (hasNext == false)
                        {
                            break;
                        }

                        TKey nextKey = consolidatedStateEnumeratorSPtr_->Current().Key;
                        if (keyComparerSPtr_->Compare(item.Key, nextKey) != 0)
                        {
                            break;
                        }
                    }
                }

                if (hasNext == false)
                {
                    copyStage_ = VolatileCopyStage::Complete;
                }

                keyMemoryBuffer.Write(static_cast<unsigned char>(VolatileStoreCopyOperation::Data));

                OperationData::SPtr resultSPtr = OperationData::Create(this->GetThisAllocator());
                resultSPtr->Append(*keyMemoryBuffer.GetBuffer(0));
                resultSPtr->Append(*valueMemoryBuffer.GetBuffer(0));

                StoreEventSource::Events->VolatileStoreCopyStreamStageData(
                    traceComponent_->PartitionId, traceComponent_->TraceTag,
                    chunkCount,
                    count_,
                    keyMemoryBuffer.Position,
                    valueMemoryBuffer.Position);

                OperationData::CSPtr resultCSPtr = resultSPtr.RawPtr();
                return resultCSPtr;
            }

            OperationData::CSPtr OnCopyStageComplete()
            {
                // TODO: Trace
                copyStage_ = VolatileCopyStage::None;

                KBuffer::SPtr operationDataBufferSPtr;
                auto status = KBuffer::Create(sizeof(unsigned char), operationDataBufferSPtr, GetThisAllocator());
                Diagnostics::Validate(status);

                unsigned char* data = static_cast<unsigned char *>(operationDataBufferSPtr->GetBuffer());
                *data = VolatileStoreCopyOperation::Complete;

                OperationData::SPtr resultSPtr = OperationData::Create(GetThisAllocator());
                resultSPtr->Append(*operationDataBufferSPtr);

                StoreEventSource::Events->VolatileStoreCopyStreamStageComplete(
                    traceComponent_->PartitionId, traceComponent_->TraceTag,
                    count_);

                OperationData::CSPtr resultCSPtr = resultSPtr.RawPtr();
                return resultCSPtr;
            }
            
            // 
            // Name                    Type        Size
            // 
            // KeySize                 ULONG32     4
            // Kind                    byte        1
            // VersionSequenceNumber   LONG64      8
            // ValueSize               int         4
            // OptionalFields          byte        1
            // 
            // Key                     TKey        KeySize
            // TTL                     LONG64      (OptionalFields & HasTTL) ? 8 : 0
            // 
            // Note: Largest Key size supported is ULONG32_MAX in bytes.
            //
            void WriteKey(
                /* [in] */ BinaryWriter& memoryBuffer,
                /* [in] */ KeyValuePair<TKey, KSharedPtr<VersionedItem<TValue>>> & item)
            {
                std::uint32_t metadataStartPosition = memoryBuffer.Position;
                STORE_ASSERT(item.Value->GetRecordKind() != RecordKind::DeletedVersion, "Got a DeletedVersionedItem");
                std::uint32_t recordPosition = memoryBuffer.Position;
                memoryBuffer.Position += sizeof(std::uint32_t); // Leave space for size to be filled later
                memoryBuffer.Write(static_cast<unsigned char>(item.Value->GetRecordKind())); // RecordKind
                memoryBuffer.Write(item.Value->GetVersionSequenceNumber());
                memoryBuffer.Write(item.Value->GetValueSize());

                unsigned char optionalFields = 0;
                memoryBuffer.Write(optionalFields);

                STORE_ASSERT(memoryBuffer.Position - metadataStartPosition == MetadataSizeBytes, "Metadata size different than expected. Expected={1} Actual={2}", MetadataSizeBytes, memoryBuffer.Position);

                std::uint32_t keyStartPosition = memoryBuffer.Position;
                keySerializerSPtr_->Write(item.Key, memoryBuffer);
                std::uint32_t keyEndPosition = memoryBuffer.Position;
                STORE_ASSERT(keyEndPosition >= keyStartPosition,
                    "keyEndPosition={1} >= keyStartPosition={2}",
                    keyEndPosition, keyStartPosition);

                // Go back and write key size
                memoryBuffer.Position = recordPosition;
                memoryBuffer.Write(static_cast<std::uint32_t>(keyEndPosition - keyStartPosition));

                // Go back to where we left off
                memoryBuffer.Position = keyEndPosition;

                // Write optional fields
                if (optionalFields & VolatileStoreCopyOptionalFlags::HasTTL)
                {
                    // TODO: Actual TTL; left here as an example
                    std::int64_t ttl = 17;
                    memoryBuffer.Write(ttl);
                }
            }

            void WriteValue(
                /* [in] */ BinaryWriter& memoryBuffer,
                /* [in] */ VersionedItem<TValue> & item)
            {
                if (item.GetRecordKind() != RecordKind::DeletedVersion)
                {
                    // Serialize the value
                    std::uint32_t valueStartPosition = memoryBuffer.Position;
                    valueSerializerSPtr_->Write(item.GetValue(), memoryBuffer);
                    std::uint32_t valueEndPosition = memoryBuffer.Position;

                    STORE_ASSERT(
                        valueEndPosition >= valueStartPosition, 
                        "valueEndPosition={1} >= valueStartPosition={2}", 
                        valueEndPosition, valueStartPosition);
                    
                    // Write the checksum of the value's bytes
                    std::uint32_t valueSize = static_cast<std::uint32_t>(valueEndPosition - valueStartPosition);
                    item.SetValueSize(valueSize);
                }
            }

            VolatileStoreCopyStream(
                /* [in] */ Data::TStore::ConsolidationManager<TKey, TValue> & consolidationManager,
                /* [in] */ IComparer<TKey> & keyComparer,
                /* [in] */ Data::StateManager::IStateSerializer<TKey> & keySerializer,
                /* [in] */ Data::StateManager::IStateSerializer<TValue> & valueSerializer,
                /* [in] */ StoreTraceComponent & traceComponent);

            KSharedPtr<Data::StateManager::IStateSerializer<TKey>> keySerializerSPtr_ = nullptr;
            KSharedPtr<Data::StateManager::IStateSerializer<TValue>> valueSerializerSPtr_ = nullptr;
            KSharedPtr<IComparer<TKey>> keyComparerSPtr_ = nullptr;

            KSharedPtr<IEnumerator<KeyValuePair<TKey, KSharedPtr<VersionedItem<TValue>>>>>
                consolidatedStateEnumeratorSPtr_ = nullptr;

            VolatileCopyStage::Enum copyStage_;

            std::int64_t count_ = 0;

            StoreTraceComponent::SPtr traceComponent_;
        };


        template<typename TKey, typename TValue>
        VolatileStoreCopyStream<TKey, TValue>::VolatileStoreCopyStream(
            /* [in] */ Data::TStore::ConsolidationManager<TKey, TValue> & consolidationManager,
            /* [in] */ IComparer<TKey> & keyComparer,
            /* [in] */ Data::StateManager::IStateSerializer<TKey> & keySerializer,
            /* [in] */ Data::StateManager::IStateSerializer<TValue> & valueSerializer,
            /* [in] */ StoreTraceComponent & traceComponent)
            : traceComponent_(&traceComponent)
            , keyComparerSPtr_(&keyComparer)
            , keySerializerSPtr_(&keySerializer)
            , valueSerializerSPtr_(&valueSerializer)
            , copyStage_(VolatileCopyStage::Version)
        {
            consolidatedStateEnumeratorSPtr_ = consolidationManager.GetAllKeysAndValuesEnumerator();
        }

        template<typename TKey, typename TValue>
        VolatileStoreCopyStream<TKey, TValue>::~VolatileStoreCopyStream()
        {
        }
    }
}