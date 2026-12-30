// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CheckpointTypes.h"
#include "Helper.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data;
using namespace Data::StateManager;
using namespace Data::Utilities;

const std::int64_t CheckpointFileAsyncEnumerator::BlockSizeSectionSize = sizeof(std::int32_t);
const std::int64_t CheckpointFileAsyncEnumerator::CheckSumSectionSize = sizeof(std::uint64_t);
const std::uint32_t CheckpointFileAsyncEnumerator::DesiredBlockSize = 32 * 1024;

ktl::StatusCode CheckpointFileAsyncEnumerator::Create(
    /* [in] */ PartitionedReplicaId const & traceId,
    /* [in] */ KWString const & fileName,
    /* [in] */ CheckpointFileBlocks const & blocks,
    /* [in] */ CheckpointFileProperties const & properties,
    /* [in] */ KAllocator & allocator,
    /* [out] */ SPtr & result) noexcept
{
    result = _new(Checkpoint_FILE_ASYNC_ENUMERATOR_TAG, allocator) CheckpointFileAsyncEnumerator(
        traceId,
        fileName,
        blocks,
        properties);

    if (result == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    if (!ktl::status::succeeded(result->Status()))
    {
        return (SPtr(std::move(result)))->Status();
    }

    return STATUS_SUCCESS;
}

// Move the async enumerator to see if more SerializableMetadata exist.
// Algorithm:
// 1. Open the file and the stream if not already open.
// 2. Read from the cache if available.
// 3. Read the next block and populate the cache if available.
ktl::Awaitable<ktl::StatusCode> CheckpointFileAsyncEnumerator::GetNextAsync(
    /* [in] */ CancellationToken const & cancellationToken,
    /* [out] */ SerializableMetadata::CSPtr & result) noexcept
{
    (void)cancellationToken;

    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_UNSUCCESSFUL;

    // If the Enumerator has been disposed, the function should not be called.
    ASSERT_IFNOT(
        isDisposed_ == false,
        "{0}: MoveNextAsync: The enumerator is disposed.",
        TraceId);

    // Step 1: If not already done, open the file and the stream.
    // MCoskun: Uses default IOPriorityHint since this operation is called during Restore.
    if (fileStreamSPtr_ == nullptr)
    {
        KWString & tmpFileName = const_cast<KWString &>(fileName_);

        status = co_await KBlockFile::CreateSparseFileAsync(
            tmpFileName,
            false, // IsWriteThrough.
            KBlockFile::eOpenExisting,
            KBlockFile::eSequentialAccess,
            fileSPtr_,
            nullptr,
            GetThisAllocator(),
            GetThisAllocationTag());
        if (ktl::status::succeeded(status) == false)
        {
            Helper::TraceErrors(
                status, TracePartitionId, ReplicaId, Helper::CheckpointFile,
                L"CheckpointFileAsyncEnumerator: Open KBlockFile failed.");

            result = nullptr;
            co_return status;
        }

        ktl::io::KFileStream::SPtr localFileStream = nullptr;
        status = ktl::io::KFileStream::Create(
            localFileStream,
            GetThisAllocator(),
            GetThisAllocationTag());
        if (ktl::status::succeeded(status) == false)
        {
            Helper::TraceErrors(
                status, TracePartitionId, ReplicaId, Helper::CheckpointFile,
                L"CheckpointFileAsyncEnumerator: Create KFileStream failed.");

            result = nullptr;
            co_return status;
        }

        status = co_await localFileStream->OpenAsync(*fileSPtr_);
        if (ktl::status::succeeded(status) == false)
        {
            Helper::TraceErrors(
                status, TracePartitionId, ReplicaId, Helper::CheckpointFile,
                L"CheckpointFileAsyncEnumerator: Open KFileStream failed.");

            result = nullptr;
            co_return status;
        }

        // Create the local FileStream and set the member only if open file stream is successful.
        // This is used to avoid CloseAsync call on fileStream if Create succeed but OpenAsync failed.
        fileStreamSPtr_ = std::move(localFileStream);
    }

    // Step 2: If there are items in the cache that have not been returned yet,
    // move the cursor and return true.
    std::int32_t count = static_cast<std::int32_t>(currentMetadata_.size());
    if (currentIndex_ < count - 1)
    {
        ++currentIndex_;

        result = currentMetadata_[currentIndex_];
        co_return STATUS_SUCCESS;
    }

    // Step 3: Since there are no items in the cache, read the next block.
    // This call populates the cache if there is another block.
    status = co_await ReadBlockAsync();
    if (ktl::status::succeeded(status))
    {
        KInvariant(!currentMetadata_.empty());
        result = currentMetadata_[currentIndex_];
    }

    co_return status;
}

// Reads the next block. If the block exists, updates the cache.
// Algorithm:
// 1. Set the file stream position if it is the first read
// 2. Check if another block exists. If not return.
// 3. Reset the cache
// 4. Read the block + checksum (Block includes the size)
// 5. Verify checksum
// 6. Populate the cache
ktl::Awaitable<ktl::StatusCode> CheckpointFileAsyncEnumerator::ReadBlockAsync() noexcept
{
    KShared$ApiEntry();
    ktl::StatusCode status = STATUS_UNSUCCESSFUL;

    // If it is the first time to read block, set the file stream position.
    if (blockIndex_ == 0)
    {
        fileStreamSPtr_->SetPosition(propertiesCSPtr_->MetadataHandle->Offset);
    }

    // Check if another block exists. If not return.
    if (blockIndex_ >= blocks_->RecordBlockSizes.size())
    {
        co_return STATUS_NOT_FOUND;
    }
    
    // Reset the cache
    currentMetadata_.clear();
    currentIndex_ = 0;

    std::uint64_t endOffset = propertiesCSPtr_->MetadataHandle->EndOffset();
    auto const blockSize = blocks_->RecordBlockSizes[blockIndex_];
    if (static_cast<std::uint64_t>(fileStreamSPtr_->GetPosition()) + blockSize > endOffset)
    {
        co_return STATUS_INTERNAL_DB_CORRUPTION;
    }

    // Read blocks from the file.  Each state provider metadata is checksummed individually.
    KBuffer::SPtr itemStream = nullptr;
    status = KBuffer::Create((DesiredBlockSize * 2), itemStream, GetThisAllocator(), GetThisAllocationTag());
    if (ktl::status::succeeded(status) == false)
    {
        Helper::TraceErrors(
            status, TracePartitionId, ReplicaId, Helper::CheckpointFile,
            L"CheckpointFileAsyncEnumerator: Create KBuffer failed.");
        co_return status;
    }

    // Read the block into memory.
    itemStream->SetSize(blockSize);
    std::uint32_t bytesRead = 0;
    status = co_await fileStreamSPtr_->ReadAsync(*itemStream, bytesRead, 0, blockSize);
    if (ktl::status::succeeded(status) == false)
    {
        Helper::TraceErrors(
            status, TracePartitionId, ReplicaId, Helper::CheckpointFile,
            L"CheckpointFileAsyncEnumerator: Read FileStream failed.");
        co_return status;
    }

    BinaryReader itemReader(*itemStream, GetThisAllocator());
    if (ktl::status::succeeded(itemReader.Status()) == false)
    {
        Helper::TraceErrors(
            itemReader.Status(), TracePartitionId, ReplicaId, Helper::CheckpointFile,
            L"CheckpointFileAsyncEnumerator: Create BinaryReader failed.");
        co_return itemReader.Status();
    }

    // Read to the end of the metadata section.
    std::uint64_t endBlockOffset = blockSize;

    while (itemReader.Position < endBlockOffset)
    {
        std::uint32_t position = itemReader.Position;

        // Read the record size and validate it is not obviously corrupted.
        if (static_cast<std::uint64_t>(position) + BlockSizeSectionSize > endBlockOffset)
        {
            co_return STATUS_INTERNAL_DB_CORRUPTION;
        }

        std::uint32_t recordSize;
        itemReader.Read(recordSize);
        std::uint32_t recordSizeWithChecksum = recordSize + CheckSumSectionSize;

        if (static_cast<std::uint64_t>(position) + static_cast<std::uint64_t>(recordSize) > endBlockOffset)
        {
            co_return STATUS_INTERNAL_DB_CORRUPTION;
        }

        if (static_cast<std::uint64_t>(position) + static_cast<std::uint64_t>(recordSizeWithChecksum) > endBlockOffset)
        {
            co_return STATUS_INTERNAL_DB_CORRUPTION;
        }

        // Compute the checksum.
        std::uint64_t computedChecksum = CRC64::ToCRC64(*itemStream, position, recordSize);

        // Read the checksum (checksum is after the record bytes).
        itemReader.Position = position + static_cast<std::uint32_t>(recordSize);
        std::uint64_t checksum;
        itemReader.Read(checksum);

        // Verify the checksum.
        if (checksum != computedChecksum)
        {
            co_return STATUS_INTERNAL_DB_CORRUPTION;
        }

        // Read and re-create the state provider metadata, now that the checksum is validated.
        itemReader.Position = position;
        SerializableMetadata::CSPtr metadataSPtr = nullptr;
        status = ReadMetadata(*PartitionedReplicaIdentifier, itemReader, GetThisAllocator(), metadataSPtr);
        CO_RETURN_ON_FAILURE(status);

        try { currentMetadata_.push_back(std::move(metadataSPtr)); }
        catch (std::bad_alloc const&)
        {
            Helper::TraceErrors(
                STATUS_INSUFFICIENT_RESOURCES, TracePartitionId, ReplicaId, Helper::CheckpointFile,
                L"CheckpointFileAsyncEnumerator: Append SerializableMetadata failed.");
            co_return STATUS_INSUFFICIENT_RESOURCES;
        }

        itemReader.Position = position + recordSizeWithChecksum;
    }

    // Block is cached then increase the block size array index.
    ++blockIndex_;
    co_return STATUS_SUCCESS;
}

// Read Metadata from the buffer
// Algorithm:
// 1. Read all properties
// 2. Check any data corruption 
// 3. Create the serializable metadata
ktl::StatusCode CheckpointFileAsyncEnumerator::ReadMetadata(
    /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
    /* [in] */ Utilities::BinaryReader & reader,
    /* [in] */ KAllocator & allocator,
    /* [out] */ SerializableMetadata::CSPtr & result) noexcept
{
    ktl::StatusCode status = STATUS_UNSUCCESSFUL;

    std::uint32_t startPosition = reader.Position;

    std::int32_t recordSize;
    reader.Read(recordSize);
    KUri::SPtr name;
    reader.Read(name);

    KString::SPtr type;
    reader.Read(type);

    FABRIC_SEQUENCE_NUMBER createLsn;
    FABRIC_SEQUENCE_NUMBER deleteLsn;
    reader.Read(createLsn);
    reader.Read(deleteLsn);

    // To read the OperationData, first read a LONG32 length. If length is -1
    // It means the OperationData is null. Otherwise, the length is the OperationData
    // buffers count. Then read each buffer. 
    OperationData::CSPtr initializationParameters = nullptr;
    status = CheckpointFileAsyncEnumerator::DeSerialize(reader, allocator, initializationParameters);
    if (ktl::status::succeeded(status) == false)
    {
        Helper::TraceErrors(
            status, traceId.TracePartitionId, traceId.ReplicaId, Helper::CheckpointFile,
            L"CheckpointFileAsyncEnumerator: DeSerialize failed.");
        result = nullptr;
        return status;
    }

    std::int32_t metadataModeValue;
    reader.Read(metadataModeValue);
    MetadataMode::Enum metadataMode = static_cast<MetadataMode::Enum>(metadataModeValue);

    std::int64_t stateProviderId;
    std::int64_t parentStateProviderId;
    reader.Read(stateProviderId);
    reader.Read(parentStateProviderId);

    std::uint32_t endPosition = reader.get_Position();
    std::int32_t readRecordSize = static_cast<std::int32_t>(endPosition - startPosition);
    ASSERT_IFNOT(
        recordSize >= 0,
        "{0}: recordSize indicates size of the buffer, it must not be negative. recordSize: {1}.",
        traceId,
        recordSize);

    if (readRecordSize != recordSize)
    {
        result = nullptr;
        return STATUS_INTERNAL_DB_CORRUPTION;
    }

    SerializableMetadata::CSPtr serializableMetadataSPtr = nullptr;
    status = SerializableMetadata::Create(
        *name,
        *type,
        stateProviderId,
        parentStateProviderId,
        createLsn,
        deleteLsn,
        metadataMode,
        allocator,
        initializationParameters.RawPtr(),
        serializableMetadataSPtr);
    if (ktl::status::succeeded(status) == false)
    {
        Helper::TraceErrors(
            status, traceId.TracePartitionId, traceId.ReplicaId, Helper::CheckpointFile,
            L"CheckpointFileAsyncEnumerator: Create SerializableMetadataCSPtr failed.");
        result = nullptr;
        return status;
    }

    result = std::move(serializableMetadataSPtr);
    return STATUS_SUCCESS;
}

ktl::StatusCode CheckpointFileAsyncEnumerator::DeSerialize(
    /* [in] */ Data::Utilities::BinaryReader & binaryReader,
    /* [in] */ KAllocator & allocator,
    /* [out] */ Data::Utilities::OperationData::CSPtr & result) noexcept
{
    result = nullptr;

    std::int32_t size = 0;
    binaryReader.Read(size);
    if (size == NULL_OPERATIONDATA)
    {
        return STATUS_SUCCESS;
    }

    // Managed records carry a single byte length, native records a complemented buffer count.
    auto items = OperationData::Create(allocator);
    auto count = size < 0 ? ~size : (size > 0 ? 1 : 0);
    for (std::int32_t i = 0; i < count; ++i)
    {
        std::uint32_t bufferSize = static_cast<std::uint32_t>(size);
        if (size < 0) { binaryReader.Read(bufferSize); }
        KBuffer::SPtr buffer = nullptr;
        auto status = KBuffer::Create(bufferSize, buffer, allocator, Checkpoint_FILE_ASYNC_ENUMERATOR_TAG);
        RETURN_ON_FAILURE(status);
        binaryReader.Read(bufferSize, buffer);
        try { items->Append(*buffer); }
        catch (ktl::Exception const& error) { return error.GetStatus(); }
    }
    result = items.RawPtr();
    return STATUS_SUCCESS;
}

ktl::StatusCode CheckpointFileAsyncEnumerator::Reset() noexcept
{
    return STATUS_NOT_IMPLEMENTED;
}

// Close FileStream and File
ktl::Awaitable<void> CheckpointFileAsyncEnumerator::CloseAsync()
{
    KShared$ApiEntry()

    if (isDisposed_ == true)
    {
        co_return;
    }

    // Note: Handle the case if KBlockFile throw exception, fileSPtr_ will be nullptr.
    if (fileStreamSPtr_ != nullptr)
    {
        ktl::StatusCode status = co_await fileStreamSPtr_->CloseAsync();
        ASSERT_IFNOT(
            ktl::status::succeeded(status),
            "{0}: CheckpointFileAsyncEnumerator: CloseAsync: Close file stream failed. Status: {1} FileName: {2}",
            TraceId,
            status,
            static_cast<wchar_t const *>(fileName_));
    }

    // Note: Handle the case if KBlockFile throw exception, fileSPtr_ will be nullptr.
    if (fileSPtr_ != nullptr)
    {
        fileSPtr_->Close();
    }

    isDisposed_ = true;

    co_return;
}

void CheckpointFileAsyncEnumerator::Dispose()
{
    ASSERT_IFNOT(
        false,
        "{0}: CheckpointFileAsyncEnumerator: Dispose: Because filestream has to be closed asynchronously, CloseAsync should be used instead.",
        TraceId);
}

CheckpointFileAsyncEnumerator::CheckpointFileAsyncEnumerator(
    /* [in] */ PartitionedReplicaId const & traceId,
    /* [in] */ KWString const & fileName,
    /* [in] */ CheckpointFileBlocks const & blocks,
    /* [in] */ CheckpointFileProperties const & properties) noexcept
    : KObject<CheckpointFileAsyncEnumerator>()
    , KShared<CheckpointFileAsyncEnumerator>()
    , PartitionedReplicaTraceComponent(traceId)
    , fileName_(fileName)
    , propertiesCSPtr_(&properties)
    , blocks_(&blocks)
{
}

CheckpointFileAsyncEnumerator::~CheckpointFileAsyncEnumerator()
{
    ASSERT_IFNOT(isDisposed_ == true, "CheckpointFileAsyncEnumerator must be disposed,");
}
