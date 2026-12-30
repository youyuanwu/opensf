// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "LogBufferTypes.h"

import std;
import opensf.common.tracing;

using namespace Data::Log;

Common::StringLiteral const TraceComponent("LogicalLogBuffer");

LogicalLogBuffer::LogicalLogBuffer(
    /* [in] */ std::uint32_t blockMetadataSize,
    /* [in] */ std::int64_t startingStreamPosition,
    /* [in] */ KIoBuffer& metadataBuffer,
    /* [in] */ KIoBuffer& pageAlignedKIoBuffer,
    /* [in] */ Data::Utilities::PartitionedReplicaId const & prId)
    : KObject()
    , KShared()
    , PartitionedReplicaTraceComponent(prId)
    , metadataSize_(blockMetadataSize)
    , metadataKIoBuffer_(&metadataBuffer)
    , pageAlignedKIoBuffer_(&pageAlignedKIoBuffer)
    , streamBlockHeader_(nullptr)
    , pageAlignedKIoBufferView_(nullptr)
    , offsetToData_(UINT32_MAX)
{
    ktl::StatusCode status = STATUS_SUCCESS;

    KIoBuffer::SPtr combined;
    KIoBufferView::SPtr view;
    
    status = KIoBuffer::CreateEmpty(combined, GetThisAllocator(), GetThisAllocationTag());
    if (!ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    status = KIoBufferView::Create(view, GetThisAllocator(), GetThisAllocationTag());
    if (!ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    combinedKIoBuffer_ = std::move(combined);
    combinedView_ = std::move(view);

    status = OpenForRead(startingStreamPosition);
    if (!ktl::status::succeeded(status))
    {
        combinedView_ = nullptr;
        combinedKIoBuffer_ = nullptr;

        SetConstructorStatus(status);
        return;
    }
}

LogicalLogBuffer::LogicalLogBuffer(
    /* [in] */ std::uint32_t blockMetadataSize,
    /* [in] */ std::uint32_t maxBlockSize,
    /* [in] */ std::int64_t streamLocation,
    /* [in] */ std::int64_t opNumber,
    /* [in] */ KGuid streamId,
    /* [in] */ Data::Utilities::PartitionedReplicaId const & prId)
    : KObject()
    , KShared()
    , PartitionedReplicaTraceComponent(prId)
    , metadataSize_(blockMetadataSize)
{
    ktl::StatusCode status = STATUS_SUCCESS;
    bool res = true;

    KIoBuffer::SPtr metadata;
    KIoBuffer::SPtr pageAligned;
    KIoBuffer::SPtr combined;
    KIoBuffer::SPtr pageAlignedView;

    void* b;
    status = KIoBuffer::CreateSimple(
        KLogicalLogInformation::FixedMetadataSize,
        metadata,
        b,
        GetThisAllocator(),
        GetThisAllocationTag());
    if (!ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    //
    // Allocate the write KIoBuffer to be the full block size requested by the caller despite the fact that some
    // data will live in the metadata portion. Consider the fact that when the block is completely full, there will be some
    // amount of data in the metadata and then the data portion will be full as well except for a gap at the end of the block
    // which is the size of the data in the metadata portion. When rounding up we will need this last block despite it not being
    // completely full.
    //
    status = KIoBuffer::CreateSimple(
        maxBlockSize,
        pageAligned,
        b,
        GetThisAllocator(),
        GetThisAllocationTag());
    if (!ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    status = KIoBuffer::CreateEmpty(combined, GetThisAllocator(), GetThisAllocationTag());
    if (!ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    status = combined->AddIoBufferReference(*metadata, 0, KLogicalLogInformation::FixedMetadataSize);
    if (!ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    status = combined->AddIoBufferReference(
        *pageAligned,
        0,
        maxBlockSize - KLogicalLogInformation::FixedMetadataSize);
    if (!ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    status = KIoBuffer::CreateEmpty(pageAlignedView, GetThisAllocator(), GetThisAllocationTag());
    if (!ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    combinedBufferStream_ = { *combined, blockMetadataSize };

    KLogicalLogInformation::MetadataBlockHeader* mdHdr;
    mdHdr = static_cast<KLogicalLogInformation::MetadataBlockHeader*>(combinedBufferStream_.GetBufferPointer());
    metadataBlockHeader_ = mdHdr;
    res = combinedBufferStream_.Skip(sizeof(KLogicalLogInformation::MetadataBlockHeader));
    KInvariant(res); // Unexpected Skip failure

    streamBlockHeader_ = static_cast<KLogicalLogInformation::StreamBlockHeader*>(combinedBufferStream_.GetBufferPointer());
    mdHdr->OffsetToStreamHeader = combinedBufferStream_.GetPosition();

    // Position the stream at 1st byte of user record
    res = combinedBufferStream_.Skip(sizeof(KLogicalLogInformation::StreamBlockHeader));
    KInvariant(res); // Unexpected skip failure

    streamBlockHeader_->Signature = KLogicalLogInformation::StreamBlockHeader::Sig;
    streamBlockHeader_->StreamOffset = streamLocation + 1;
    streamBlockHeader_->HighestOperationId = opNumber;
    streamBlockHeader_->StreamId = streamId;
    streamBlockHeader_->HeaderCRC64 = 0;
    streamBlockHeader_->DataCRC64 = 0;
    streamBlockHeader_->DataSize = 0;
    streamBlockHeader_->Reserved = 0;

    offsetToData_ = mdHdr->OffsetToStreamHeader + sizeof(KLogicalLogInformation::StreamBlockHeader);

    metadataKIoBuffer_ = std::move(metadata);
    pageAlignedKIoBuffer_ = std::move(pageAligned);
    combinedKIoBuffer_ = std::move(combined);
    pageAlignedKIoBufferView_ = std::move(pageAlignedView);
}

LogicalLogBuffer::~LogicalLogBuffer()
{
}

ktl::StatusCode LogicalLogBuffer::CreateWriteBuffer(
    /* [in] */ std::uint32_t allocationTag,
    /* [in] */ KAllocator& allocator,
    /* [in] */ std::uint32_t blockMetadataSize,
    /* [in] */ std::uint32_t maxBlockSize,
    /* [in] */ std::int64_t streamLocation,
    /* [in] */ std::int64_t opNumber,
    /* [in] */ KGuid streamId,
    /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
    /* [out] */ LogicalLogBuffer::SPtr& writeBuffer)
{
    ktl::StatusCode status;

    writeBuffer = _new(allocationTag, allocator) LogicalLogBuffer(
        blockMetadataSize,
        maxBlockSize,
        streamLocation,
        opNumber,
        streamId,
        prId);

    if (!writeBuffer)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory(0, status, nullptr, 0, 0);
        return status;
    }

    status = writeBuffer->Status();
    if (!ktl::status::succeeded(status))
    {
        return std::move(writeBuffer)->Status();
    }

    return STATUS_SUCCESS;
}

ktl::StatusCode LogicalLogBuffer::CreateReadBuffer(
    /* [in] */ std::uint32_t allocationTag,
    /* [in] */ KAllocator& allocator,
    /* [in] */ std::uint32_t blockMetadataSize,
    /* [in] */ std::int64_t startingStreamPosition,
    /* [in] */ KIoBuffer& metadataBuffer,
    /* [in] */ KIoBuffer& pageAlignedKIoBuffer,
    /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
    /* [out] */ LogicalLogBuffer::SPtr& readBuffer)
{
    ktl::StatusCode status;

    readBuffer = _new(allocationTag, allocator) LogicalLogBuffer(
        blockMetadataSize,
        startingStreamPosition,
        metadataBuffer,
        pageAlignedKIoBuffer,
        prId);

    if (!readBuffer)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory(0, status, nullptr, 0, 0);
        return status;
    }

    status = readBuffer->Status();
    if (!ktl::status::succeeded(status))
    {
        return std::move(readBuffer)->Status();
    }

    return STATUS_SUCCESS;
}

ktl::StatusCode LogicalLogBuffer::OpenForRead(/* [in] */ std::int64_t streamPosition)
{
    ktl::StatusCode status = STATUS_SUCCESS;
    bool res = true;

    combinedKIoBuffer_->Clear();
    status = combinedKIoBuffer_->AddIoBufferReference(
        *metadataKIoBuffer_,
        0,
        metadataKIoBuffer_->QuerySize());
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - OpenForRead - Failed to add reference to combined buffer for metadata. Size {1}, Status {2}",
            TraceId,
            metadataKIoBuffer_->QuerySize(),
            status);

        return status;
    }

    status = combinedKIoBuffer_->AddIoBufferReference(
        *pageAlignedKIoBuffer_,
        0,
        pageAlignedKIoBuffer_->QuerySize());
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - OpenForRead - Failed to add reference to combined buffer for pagealignedbuffer. Size {1}, Status {2}",
            TraceId,
            pageAlignedKIoBuffer_->QuerySize(),
            status);

        return status;
    }

    combinedBufferStream_ = { *combinedKIoBuffer_, metadataSize_ };

    res = combinedBufferStream_.Reuse(*combinedKIoBuffer_, metadataSize_);
    KInvariant(res);

    // Parse the log stream physical record
    KLogicalLogInformation::MetadataBlockHeader* mdHdr;
    mdHdr = static_cast<KLogicalLogInformation::MetadataBlockHeader*>(combinedBufferStream_.GetBufferPointer());

    res = combinedBufferStream_.PositionTo(mdHdr->OffsetToStreamHeader);
    KInvariant(res);

    streamBlockHeader_ = static_cast<KLogicalLogInformation::StreamBlockHeader*>(combinedBufferStream_.GetBufferPointer());

    // Position the stream at 1st byte of user record
    res = combinedBufferStream_.Skip(sizeof(KLogicalLogInformation::StreamBlockHeader));
    KInvariant(res);

    offsetToData_ = mdHdr->OffsetToStreamHeader + sizeof(KLogicalLogInformation::StreamBlockHeader);

    // Compute position and limits of the KIoBufferStream
    KInvariant(streamBlockHeader_->StreamOffset > 0);
    std::int64_t recordOffsetToDesiredPosition = streamPosition - (streamBlockHeader_->StreamOffset - 1);

    if ((recordOffsetToDesiredPosition < 0) || (recordOffsetToDesiredPosition >= streamBlockHeader_->DataSize))
    {
        WriteInfo(
            TraceComponent,
            "{0} - OpenForRead - streamPosition: {1}, streamOffset: {2}, dataSize: {3}, recordOffsetToDesiredPosition: {4}, headTruncationPoint: {5}, highestOperationId: {6}",
            TraceId,
            streamPosition,
            streamBlockHeader_->StreamOffset,
            streamBlockHeader_->DataSize,
            recordOffsetToDesiredPosition,
            streamBlockHeader_->HeadTruncationPoint,
            streamBlockHeader_->HighestOperationId);
    }

    // Rather than building a "size" into the stream, supply the stream with a properly-sized KIoBufferView
    combinedView_->SetView(*combinedKIoBuffer_, 0, offsetToData_ + streamBlockHeader_->DataSize);

    std::int64_t initialOffset = recordOffsetToDesiredPosition + offsetToData_;
    KAssert(initialOffset >= 0);
    KAssert(initialOffset <= UINT32_MAX);
    res = combinedBufferStream_.Reuse(*combinedView_, static_cast<std::uint32_t>(initialOffset));
    KInvariant(res);

    return STATUS_SUCCESS;
}

void LogicalLogBuffer::Dispose()
{
    Dispose(true);
}

void LogicalLogBuffer::Dispose(/* [in] */ bool isDisposing)
{
    if (isDisposing)
    {
        if (metadataKIoBuffer_ != nullptr)
        {
            metadataKIoBuffer_->Clear();
        }

        if (pageAlignedKIoBuffer_ != nullptr)
        {
            pageAlignedKIoBuffer_->Clear();
        }

        if (combinedKIoBuffer_ != nullptr)
        {
            combinedKIoBuffer_->Clear();
        }

        if (combinedView_ != nullptr)
        {
            combinedView_->Clear();
        }

        combinedBufferStream_.Reset();

        streamBlockHeader_ = nullptr;
        metadataBlockHeader_ = nullptr;
    }
}

ktl::StatusCode LogicalLogBuffer::Intersects(
    /* [out] */ bool& intersects,
    /* [in] */ std::int64_t streamOffset,
    /* [in] */ std::int32_t size) const
{
    if (size <= 0)
    {
        WriteWarning(
            TraceComponent,
            "{0} - Intersects - size <= 0. size {1}",
            TraceId,
            size);

        return K_STATUS_OUT_OF_BOUNDS;
    }

    if (!IsSealed)
    {
        std::int64_t sizeOfUserDataInBuffer = combinedBufferStream_.GetPosition() - offsetToData_;
        std::int64_t bufferBaseStreamOffset = streamBlockHeader_->StreamOffset - 1;

        intersects = !((streamOffset >= (bufferBaseStreamOffset + sizeOfUserDataInBuffer) ||
            ((streamOffset + size) <= bufferBaseStreamOffset)));
    }
    else
    {
        intersects = false;
    }

    return STATUS_SUCCESS;
}

ktl::StatusCode LogicalLogBuffer::SetPosition(/* [in] */ std::int64_t bufferOffset)
{
    if ((bufferOffset > UINT32_MAX) || (bufferOffset < 0))
    {
        WriteWarning(
            TraceComponent,
            "{0} - SetPosition - invalid bufferOffset (> UINT32_MAX or < 0). bufferOffset: {1}, UINT32_MAX: {2}",
            TraceId,
            bufferOffset,
            UINT32_MAX);

        return K_STATUS_OUT_OF_BOUNDS;
    }

    std::uint32_t requestedOffset = static_cast<std::uint32_t>(bufferOffset);
    if (requestedOffset >= (combinedBufferStream_.Length - offsetToData_))
    {
        WriteWarning(
            TraceComponent,
            "{0} - SetPosition - invalid bufferOffset (past data region). bufferOffset: {1}, combinedBufferStream.Length: {2}, offsetToData: {3}",
            TraceId,
            bufferOffset,
            combinedBufferStream_.Length,
            offsetToData_);

        return K_STATUS_OUT_OF_BOUNDS;
    }

    bool res = combinedBufferStream_.PositionTo(offsetToData_ + requestedOffset);
    KInvariant(res);  // Internal size or offset inconsistency

    return STATUS_SUCCESS;
}


ktl::StatusCode LogicalLogBuffer::Put(
    /* [out] */ std::uint32_t& bytesWritten,
    /* [in] */ std::uint8_t const * toWrite,
    /* [in] */ std::uint32_t size)
{
    ktl::StatusCode status = STATUS_SUCCESS;

    std::uint32_t todo = std::min(size, combinedBufferStream_.Length - combinedBufferStream_.Position);
    if (todo > 0)
    {
        status = combinedBufferStream_.Put(toWrite, todo);
        if (!ktl::status::succeeded(status))
        {
            WriteWarning(
                TraceComponent,
                "{0} - Put - combinedBufferStream put failure.  size: {1}, combinedBufferStream.Length: {2}, combinedBufferStream.GetPosition: {3}, todo: {4}, status: {5}",
                TraceId,
                size,
                combinedBufferStream_.Length,
                combinedBufferStream_.Position,
                todo,
                status);

            return status;
        }
    }

    bytesWritten = todo;
    return STATUS_SUCCESS;
}

ktl::StatusCode LogicalLogBuffer::Put(
    /* [out] */ std::uint32_t& bytesWritten,
    /* [in] */ std::uint8_t const * buffer,
    /* [in] */ std::int32_t offset,
    /* [in] */ std::uint32_t count)
{
    KAssert(offset >= 0);
    ktl::StatusCode status = STATUS_SUCCESS;
    std::uint32_t done;
    std::uint8_t const * inPtr = &buffer[offset];

    status = Put(done, inPtr, count);
    if (!ktl::status::succeeded(status))
    {
        WriteWarning(
            TraceComponent,
            "{0} - Put - internal put failure. offset: {1}, count: {2}, status: {3}",
            TraceId,
            offset,
            count,
            status);

        return status;
    }

    bytesWritten = done;
    return STATUS_SUCCESS;
}

ktl::StatusCode LogicalLogBuffer::Get(
    /* [out] */ std::uint8_t* dest,
    /* [out] */ std::uint32_t& bytesRead,
    /* [in] */ std::uint32_t size)
{
    std::uint32_t todo = std::min(size, combinedBufferStream_.Length - combinedBufferStream_.GetPosition());
    if (todo > 0)
    {
        bool res = combinedBufferStream_.Pull(dest, todo);
        if (!res)
        {
            WriteWarning(
                TraceComponent,
                "{0} - Get - combinedBufferStream get failure. size: {1}, combinedBufferStream.Length: {2}, combinedBufferStream.GetPosition: {3}, todo: {4}",
                TraceId,
                size,
                combinedBufferStream_.Length,
                combinedBufferStream_.Position,
                todo);

            return K_STATUS_OUT_OF_BOUNDS;
        }
    }

    bytesRead = todo;
    return STATUS_SUCCESS;
}

ktl::StatusCode LogicalLogBuffer::Get(
    /* [out] */ std::uint8_t* buffer,
    /* [out] */ std::uint32_t& bytesRead,
    /* [in] */ std::int32_t offset,
    /* [in] */ std::uint32_t size)
{
    KAssert(offset >= 0);
    ktl::StatusCode status = STATUS_SUCCESS;
    std::uint32_t done;
    std::uint8_t* outPtr = &buffer[offset];

    status = Get(outPtr, done, size);
    if (!ktl::status::succeeded(status))
    {
        WriteWarning(
            TraceComponent,
            "{0} - Get - internal get failure. offset {1}, size {2}, status {3}",
            TraceId,
            offset,
            size,
            status);

        return status;
    }

    bytesRead = done;
    return STATUS_SUCCESS;
}

class CrcIterator
{
public:

    CrcIterator() : dataCrc_(0) {}

    ktl::StatusCode
    HashFunc(
        /* [in] */ void* ioBufferFragment,
        /* [in][out] */ std::uint32_t& fragmentSize)
    {
        dataCrc_ = KChecksum::Crc64(ioBufferFragment, fragmentSize, dataCrc_);
        return STATUS_SUCCESS;
    }

    __declspec(property(get = get_DataCrc)) std::uint64_t DataCrc;
    std::uint64_t get_DataCrc() const { return dataCrc_; }

private:

    std::uint64_t dataCrc_;
};

ktl::StatusCode LogicalLogBuffer::SealForWrite(
    /* [in] */ std::int64_t currentHeadTruncationPoint,
    /* [in] */ bool isBarrier,
    /* [out] */ KIoBuffer::SPtr& metadataBuffer,
    /* [out] */ std::uint32_t& metadataSize,
    /* [out] */ KIoBuffer::SPtr& pageAlignedBuffer,
    /* [out] */ std::int64_t& userSizeOfStreamData,
    /* [out] */ std::int64_t& asnOfRecord,
    /* [out] */ std::int64_t& opOfRecord)
{
    ktl::StatusCode status = STATUS_SUCCESS;

    std::uint32_t trimSize = 0;
    std::uint32_t dataResidingOutsideMetadata = 0;
    CrcIterator crcIterator;

    metadataBlockHeader_->Flags = isBarrier ? KLogicalLogInformation::MetadataBlockHeader::IsEndOfLogicalRecord : 0;

    streamBlockHeader_->DataSize = combinedBufferStream_.GetPosition() - offsetToData_;
    streamBlockHeader_->HeadTruncationPoint = currentHeadTruncationPoint;
    pageAlignedKIoBufferView_->Clear();

    // Compute CRC64 for record data
    if ((offsetToData_ < KLogicalLogInformation::FixedMetadataSize) &&
        ((offsetToData_ + streamBlockHeader_->DataSize) <= KLogicalLogInformation::FixedMetadataSize))
    {
        // no data outside the metadata buffer 
        metadataSize = offsetToData_ + streamBlockHeader_->DataSize;
    }
    else
    {
        //
        // Compute how much of the metadata is being used. It should be the entire 4K block minus the
        // space reserved by the physical logger
        //
        metadataSize = KLogicalLogInformation::FixedMetadataSize - metadataSize_;
        bool res = combinedBufferStream_.PositionTo(offsetToData_);
        KInvariant(res);

        // todo: fix this typo in KIoBufferStream...
        KIoBufferStream::InterationCallback localHashFunc(&crcIterator, &CrcIterator::HashFunc);
        status = combinedBufferStream_.Iterate(localHashFunc, streamBlockHeader_->DataSize);
        KInvariant(ktl::status::succeeded(status));

        //
        // Compute the number of data blocks that are needed to hold the data that is within the payload 
        // data buffer. This excludes the payload data in the metadata portion
        //
        KInvariant(!(offsetToData_ > MetadataBlockSize));
        dataResidingOutsideMetadata = streamBlockHeader_->DataSize - (MetadataBlockSize - offsetToData_);
        trimSize = ((((dataResidingOutsideMetadata)+(MetadataBlockSize - 1)) / MetadataBlockSize)*MetadataBlockSize);
        status = pageAlignedKIoBufferView_->AddIoBufferReference(
            *pageAlignedKIoBuffer_,
            0,
            trimSize);
        if (!ktl::status::succeeded(status))
        {
            WriteError(
                TraceComponent,
                "{0} - SealForWrite - Failed to add reference to pagealigned buffer view for pagealigned buffer. Status {1}",
                TraceId,
                status);

            return status;
        }
    }
    streamBlockHeader_->DataCRC64 = crcIterator.DataCrc;

    // Now compute blk heard crc
    streamBlockHeader_->HeaderCRC64 = KChecksum::Crc64(streamBlockHeader_, sizeof(KLogicalLogInformation::StreamBlockHeader));

    // Build results
    metadataBuffer = metadataKIoBuffer_;
    pageAlignedBuffer = pageAlignedKIoBufferView_;
    userSizeOfStreamData = streamBlockHeader_->DataSize;
    asnOfRecord = streamBlockHeader_->StreamOffset;
    opOfRecord = streamBlockHeader_->HighestOperationId;

    return STATUS_SUCCESS;
}
