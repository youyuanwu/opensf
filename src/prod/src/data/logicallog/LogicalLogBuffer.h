// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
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
                /* [out] */ bool& intersects,
                /* [in] */ std::int64_t streamOffset,
                /* [in] */ std::int32_t size = 1) const;

            ktl::StatusCode SetPosition(/* [in] */ std::int64_t bufferOffset);

            ktl::StatusCode Put(
                /* [out] */ std::uint32_t& bytesWritten,
                /* [in] */ std::byte const * toWrite,
                /* [in] */ std::uint32_t size);

            ktl::StatusCode Put(
                /* [out] */ std::uint32_t& bytesWritten,
                /* [in] */ std::byte const * buffer,
                /* [in] */ std::int32_t offset,
                /* [in] */ std::uint32_t count);

            ktl::StatusCode Get(
                /* [out] */ std::byte* dest,
                /* [out] */ std::uint32_t& bytesRead,
                /* [in] */ std::uint32_t size);

            ktl::StatusCode Get(
                /* [out] */ std::byte* buffer,
                /* [out] */ std::uint32_t& bytesRead,
                /* [in] */ std::int32_t offset,
                /* [in] */ std::uint32_t size);

            ktl::StatusCode SealForWrite(
                /* [in] */ std::int64_t currentHeadTruncationPoint,
                /* [in] */ bool isBarrier,
                /* [out] */ KIoBuffer::SPtr& metadataBuffer,
                /* [out] */ std::uint32_t& metadataSize,
                /* [out] */ KIoBuffer::SPtr& pageAlignedBuffer,
                /* [out] */ std::int64_t& userSizeOfStreamData,
                /* [out] */ std::int64_t& asnOfRecord,
                /* [out] */ std::int64_t& opOfRecord);

            static ktl::StatusCode CreateReadBuffer(
                /* [in] */ std::uint32_t allocationTag,
                /* [in] */ KAllocator& allocator,
                /* [in] */ std::uint32_t blockMetadataSize,
                /* [in] */ std::int64_t startingStreamPosition,
                /* [in] */ KIoBuffer& metadataBuffer,
                /* [in] */ KIoBuffer& pageAlignedKIoBuffer,
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [out] */ LogicalLogBuffer::SPtr& readBuffer);

            static ktl::StatusCode CreateWriteBuffer(
                /* [in] */ std::uint32_t allocationTag,
                /* [in] */ KAllocator& allocator,
                /* [in] */ std::uint32_t blockMetadataSize,
                /* [in] */ std::uint32_t maxBlockSize,
                /* [in] */ std::int64_t streamLocation,
                /* [in] */ std::int64_t opNumber,
                /* [in] */ KGuid streamId,
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [out] */ LogicalLogBuffer::SPtr& writeBuffer);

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

            void Dispose(/* [in] */ bool isDisposing);

            FAILABLE
            LogicalLogBuffer(
                /* [in] */ std::uint32_t blockMetadataSize,
                /* [in] */ std::int64_t startingStreamPosition,
                /* [in] */ KIoBuffer& metadataBuffer,
                /* [in] */ KIoBuffer& pageAlignedKIoBuffer,
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId);

            FAILABLE
            LogicalLogBuffer(
                /* [in] */ std::uint32_t blockMetadataSize,
                /* [in] */ std::uint32_t maxBlockSize,
                /* [in] */ std::int64_t streamLocation,
                /* [in] */ std::int64_t opNumber,
                /* [in] */ KGuid streamId,
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId);

            ktl::StatusCode OpenForRead(/* [in] */ std::int64_t streamPosition);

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
