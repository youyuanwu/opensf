// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "data/logicallog/ILogicalLog.h"
#include "data/utilities/CollectionTypes.h"
#include "data/utilities/PartitionedReplicaTraceComponent.h"

namespace Data
{
    namespace LoggingReplicator
    {
        // Memory log implementation of the ILogicalLog interface
        // Memory buffers are allocated in multiple of "CHUNK_SIZE" which is 64K by default
        //
        // This log is NOT thread safe for a general purpose usage
        // However, in the context of the replicator's usage of this log, it is safe to do multiple reads from the replicators, while performing writes.
        //      1. There is only 1 AppendAsync() or FlushAsync() or TruncateHead() invoked at any time (Write)
        //      2. Any Read call is guaranteed to be at an offset greater than head of the log's position and offset lesser than tail of the log's position
        //      3. Reads and writes can happen concurrently with the above 2 limitations
        //
        // Due to the above guarantees, this log can be "lock free", but still requires a concurrent dictionary to keep track of all the buffers to be able to index into a
        // memory offset very quickly (in constant time). In other words, writes to the same chunk do not needed need to be protected, and the concurrent dictionary (which uses
        // locks internally) will protect adding and removing chunks (Append and Truncate)
        //
        // Additionally, since TruncateHead can happen while a read is going on, we need a thread safe data structure to keep track of the buffers
        // 
        // Finally, memory is freed up only in multiples of CHUNKs
        class MemoryLog
            : public KObject<MemoryLog>
            , public KShared<MemoryLog>
            , public Log::ILogicalLog
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LR>
        {
            K_FORCE_SHARED(MemoryLog)
            K_SHARED_INTERFACE_IMP(ILogicalLog)
            K_SHARED_INTERFACE_IMP(IDisposable)

        private:
            class ReadStream;

        public:
            static std::uint32_t ChunkSize; // Exposed for testability, defaults to 64K

            static ktl::StatusCode Create(
                Data::Utilities::PartitionedReplicaId const & traceId,
                KAllocator& allocator,
                MemoryLog::SPtr & memoryLogicalLog);

            void Dispose() override;

            __declspec(property(get = get_Head)) std::uint64_t Head;
            std::uint64_t get_Head() const noexcept
            {
                return head_;
            }

            __declspec(property(get = get_Tail)) std::uint64_t Tail;
            std::uint64_t get_Tail() const noexcept
            {
                return tail_;
            }

            // Exposed for testability
            __declspec(property(get = get_Chunks)) Utilities::ConcurrentHashTable<std::uint32_t, KBuffer::SPtr>::SPtr Chunks;
            Utilities::ConcurrentHashTable<std::uint32_t, KBuffer::SPtr>::SPtr get_Chunks() const noexcept
            {
                return chunksSPtr_;
            }

        public:
#pragma region ILogicalLog
            ktl::Awaitable<ktl::StatusCode> CloseAsync(ktl::CancellationToken const & cancellationToken) override;

            void Abort() override;
            bool GetIsFunctional() override;
            std::int64_t GetLength() const override;
            std::int64_t GetWritePosition() const override;
            std::int64_t GetReadPosition() const override;
            std::int64_t GetHeadTruncationPosition() const override;
            std::int64_t GetMaximumBlockSize() const override;
            std::uint32_t GetMetadataBlockHeaderSize() const override;
            std::uint64_t GetSize() const override;
            std::uint64_t GetSpaceRemaining() const override;

            ktl::StatusCode CreateReadStream(Log::ILogicalLogReadStream::SPtr& Stream, std::int32_t SequentialAccessReadSize) override;
            void SetSequentialAccessReadSize(Log::ILogicalLogReadStream& LogStream, std::int32_t SequentialAccessReadSize) override;

            ktl::Awaitable<ktl::StatusCode> ReadAsync(
                std::int32_t& BytesRead,
                KBuffer& Buffer,
                std::uint32_t Offset,
                std::uint32_t Count,
                std::uint32_t BytesToRead,
                ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;

            ktl::StatusCode SeekForRead(std::int64_t Offset, Common::SeekOrigin::Enum Origin) override;

            ktl::Awaitable<ktl::StatusCode> AppendAsync(
                KBuffer const & Buffer,
                std::int32_t OffsetIntoBuffer,
                std::uint32_t Count,
                ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;

            ktl::Awaitable<ktl::StatusCode> FlushWithMarkerAsync(ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;

            ktl::Awaitable<ktl::StatusCode> FlushAsync(ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> TruncateHead(std::int64_t StreamOffset) override;
            ktl::Awaitable<ktl::StatusCode> TruncateTail(std::int64_t StreamOffset, ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> WaitCapacityNotificationAsync(std::uint32_t PercentOfSpaceUsed, ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> WaitBufferFullNotificationAsync(ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> ConfigureWritesToOnlyDedicatedLogAsync(ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> ConfigureWritesToSharedAndDedicatedLogAsync(ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> QueryLogUsageAsync(std::uint32_t& PercentUsage, ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
#pragma endregion

        private:

            MemoryLog(Data::Utilities::PartitionedReplicaId const & traceId);
            std::uint64_t head_;
            std::uint64_t tail_;

            Utilities::ConcurrentHashTable<std::uint32_t, KBuffer::SPtr>::SPtr chunksSPtr_;
        private:
            // Moves the tail forward by appendSize, allocating a new chunk if necessary. This is not thread-safe
            ktl::StatusCode UpdateTail(std::uint32_t appendSize);

            // Copies data from the input buffer to the last chunk of the log. Assumes there are no other concurrent writes to the same chunk
            void CopyFromBufferToTailChunk(KBuffer const & buffer, std::uint32_t offset, std::uint32_t count);

            // Reads data from the log into the input buffer. Assumes there are no concurrent writes to the chunks being read
            std::uint32_t InternalRead(KBuffer & buffer, std::uint64_t readPosition, std::uint32_t offset, std::uint32_t count);

            // Copies data from a single chunk in the log to the input buffer. Assumes there are no concurrent writes to the same chunk
            void CopyToBufferFromChunk(
                KBuffer & buffer,
                std::uint32_t offset,
                std::uint32_t chunkIndex,
                std::uint32_t chunkStartPosition,
                std::uint32_t count);

            // Gets the end offset for the chunk the given offset is in
            static std::uint64_t GetChunkEndOffset(std::uint64_t offset);
        };
    }
}