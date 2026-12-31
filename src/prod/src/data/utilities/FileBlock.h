// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstring>

namespace Data
{
    namespace Utilities
    {
        // Represents a checksum block of data within a file.
        // It can serialize/deserialize a block from the given stream.
        template <typename TBlockSPtr>
        class FileBlock
        {
        public:
            typedef KDelegate<TBlockSPtr(
                /* [in] */ BinaryReader & binaryReader,
                /* [in] */ BlockHandle const & handle,
                /* [in] */ KAllocator & allocator)> DeserializerFunc;
            typedef KDelegate<void(/* [in] */ BinaryWriter & binaryWriter)> SerializerFunc;

            static ktl::Awaitable<TBlockSPtr> ReadBlockAsync(
                /* [in] */ ktl::io::KStream & stream,
                /* [in] */ BlockHandle & blockHandle,
                /* [in] */ DeserializerFunc deserializerFunc,
                /* [in] */ KAllocator & allocator,
                /* [in] */ ktl::CancellationToken const & cancellationToken)
            {
                ktl::StatusCode status = STATUS_UNSUCCESSFUL;

                KBuffer::SPtr buffer = nullptr;
                std::uint32_t bytesRead = 0;
                std::uint32_t bytesToRead = 0;

                stream.SetPosition(static_cast<std::int64_t>(blockHandle.Offset));

                std::uint64_t blockSize = blockHandle.Size;
                std::uint64_t blockSizeWithChecksum = blockSize + sizeof(std::uint64_t);

                status = KBuffer::Create(
                    static_cast<std::uint32_t>(blockSizeWithChecksum),
                    buffer,
                    allocator);
                THROW_ON_FAILURE(status);

                bytesToRead = static_cast<std::uint32_t>(blockSizeWithChecksum);

                status = co_await stream.ReadAsync(
                    *buffer,
                    bytesRead,
                    0,
                    bytesToRead);
                THROW_ON_FAILURE(status);

                ASSERT_IFNOT(
                    bytesRead == bytesToRead, 
                    "Bytes read: {0} not equal to bytes to read: {1}", 
                    bytesRead, bytesToRead);

                auto blockChecksum = CRC64::ToCRC64(*buffer, 0, static_cast<std::uint32_t>(blockSize));
                auto checksum = ToUInt64(static_cast<std::byte const*>(buffer->GetBuffer()), static_cast<std::uint32_t>(blockSize));
                if(blockChecksum != checksum)
                {
                    throw ktl::Exception(STATUS_INTERNAL_DB_CORRUPTION);
                }

                BinaryReader reader(*buffer, allocator);

                BlockHandle::SPtr newBlockHandle = nullptr;
                status = BlockHandle::Create(0, blockHandle.Size, allocator, newBlockHandle);

                cancellationToken.ThrowIfCancellationRequested();

                co_return deserializerFunc(reader, *newBlockHandle, allocator);
            }

            static ktl::Awaitable<ktl::StatusCode> WriteBlockAsync(
                /* [in] */ ktl::io::KStream & stream,
                /* [in] */ SerializerFunc serializerFunc,
                /* [in] */ KAllocator & allocator,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ BlockHandle::SPtr & result) noexcept
            {
                ktl::StatusCode status = STATUS_UNSUCCESSFUL;

                BinaryWriter binaryWriter(allocator);
                serializerFunc(binaryWriter);

                if (cancellationToken.IsCancellationRequested)
                {
                    co_return STATUS_CANCELLED;
                }

                auto blockSize = binaryWriter.get_Position();
                auto buffer = binaryWriter.GetBuffer(0);
                auto checksum = CRC64::ToCRC64(*buffer, 0, blockSize);

                std::int64_t position = stream.GetPosition();
                status  = BlockHandle::Create(position, blockSize, allocator, result);

                binaryWriter.Write(checksum);
                std::uint32_t blockSizeWithChecksum = static_cast<std::uint32_t>(binaryWriter.get_Position());

                status = co_await stream.WriteAsync(*binaryWriter.GetBuffer(0), 0, blockSizeWithChecksum);

                co_return status;
            }

            static std::uint64_t ToUInt64(/* [in] */ std::byte const value[], /* [in] */ std::uint32_t startIndex)
            {
                std::uint64_t result;
                std::memcpy(&result, value + startIndex, sizeof(result));
                return result;
            }
        };
    }
}
