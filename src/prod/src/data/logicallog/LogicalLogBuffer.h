// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace Log
    {
        class LogicalLogBuffer
            : public KObject<LogicalLogBuffer>
            , public KShared<LogicalLogBuffer>
            , public Utilities::IDisposable
            , public Data::Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LogicalLog>
        {
            K_FORCE_SHARED(LogicalLogBuffer)
            K_SHARED_INTERFACE_IMP(IDisposable)

        public:

            void Dispose() override;

            ktl::StatusCode Intersects(
                bool& intersects,
                std::int64_t streamOffset,
                std::int32_t size = 1) const;

            ktl::StatusCode SetPosition(std::int64_t bufferOffset);

            ktl::StatusCode Put(
                std::uint32_t& bytesWritten,
                std::uint8_t const * toWrite,
                std::uint32_t size);

            ktl::StatusCode Put(
                std::uint32_t& bytesWritten,
                std::uint8_t const * buffer,
                std::int32_t offset,
                std::uint32_t count);

            ktl::StatusCode Get(
                std::uint8_t* dest,
                std::uint32_t& bytesRead,
                std::uint32_t size);

            ktl::StatusCode Get(
                std::uint8_t* buffer,
                std::uint32_t& bytesRead,
                std::int32_t offset,
                std::uint32_t size);

            ktl::StatusCode SealForWrite(
                std::int64_t currentHeadTruncationPoint,
                bool isBarrier,
                KIoBuffer::SPtr& metadataBuffer,
                std::uint32_t& metadataSize,
                KIoBuffer::SPtr& pageAlignedBuffer,
                std::int64_t& userSizeOfStreamData,
                std::int64_t& asnOfRecord,
                std::int64_t& opOfRecord);

            static ktl::StatusCode CreateReadBuffer(
                std::uint32_t allocationTag,
                KAllocator& allocator,
                std::uint32_t blockMetadataSize,
                std::int64_t startingStreamPosition,
                KIoBuffer& metadataBuffer,
                KIoBuffer& pageAlignedKIoBuffer,
                Data::Utilities::PartitionedReplicaId const & prId,
                LogicalLogBuffer::SPtr& readBuffer);

            static ktl::StatusCode CreateWriteBuffer(
                std::uint32_t allocationTag,
                KAllocator& allocator,
                std::uint32_t blockMetadataSize,
                std::uint32_t maxBlockSize,
                std::int64_t streamLocation,
                std::int64_t opNumber,
                KGuid streamId,
                Data::Utilities::PartitionedReplicaId const & prId,
                LogicalLogBuffer::SPtr& writeBuffer);

            __declspec(property(get = get_IsSealed)) bool IsSealed;
            bool get_IsSealed() const { return streamBlockHeader_->HeaderCRC64 != 0; }

            __declspec(property(get = get_BasePosition)) std::int64_t BasePosition;
            std::int64_t get_BasePosition() const { return streamBlockHeader_->StreamOffset - 1; }

            __declspec(property(get = get_SizeWritten)) std::int64_t SizeWritten;
            std::int64_t get_SizeWritten() const { return combinedBufferStream_.GetPosition() - offsetToData_; }

            __declspec(property(get = get_SizeLeftToRead)) std::uint32_t SizeLeftToRead;
            std::uint32_t get_SizeLeftToRead() const { return combinedBufferStream_.Length - combinedBufferStream_.GetPosition(); }

            __declspec(property(get = get_MetadataBuffer)) KIoBuffer& MetadataBufffer;
            KIoBuffer& get_MetadataBuffer() const { return *metadataKIoBuffer_; }

            __declspec(property(get = get_pageAlignedBuffer)) KIoBuffer& PageAlignedBufffer;
            KIoBuffer& get_PageAlignedBuffer() const { return *pageAlignedKIoBuffer_; }

            __declspec(property(get = get_NumberOfBytes)) std::uint32_t NumberOfBytes;
            std::uint32_t get_NumberOfBytes() const { return combinedBufferStream_.Length; }

        private:

            void Dispose(bool isDisposing);

            FAILABLE
            LogicalLogBuffer(
                std::uint32_t blockMetadataSize,
                std::int64_t startingStreamPosition,
                KIoBuffer& metadataBuffer,
                KIoBuffer& pageAlignedKIoBuffer,
                Data::Utilities::PartitionedReplicaId const & prId);

            FAILABLE
            LogicalLogBuffer(
                std::uint32_t blockMetadataSize,
                std::uint32_t maxBlockSize,
                std::int64_t streamLocation,
                std::int64_t opNumber,
                KGuid streamId,
                Data::Utilities::PartitionedReplicaId const & prId);

            ktl::StatusCode OpenForRead(std::int64_t streamPosition);

            const std::uint32_t MetadataBlockSize = 4096;

            KIoBuffer::SPtr metadataKIoBuffer_;
            KIoBuffer::SPtr pageAlignedKIoBuffer_;
            KIoBuffer::SPtr pageAlignedKIoBufferView_;
            KIoBuffer::SPtr combinedKIoBuffer_;
            std::uint32_t const metadataSize_;
            LogicalLogKIoBufferStream combinedBufferStream_;
            std::uint32_t offsetToData_;
            KLogicalLogInformation::StreamBlockHeader* streamBlockHeader_;
            KLogicalLogInformation::MetadataBlockHeader* metadataBlockHeader_;
            KIoBufferView::SPtr combinedView_;
        };
    }
}
