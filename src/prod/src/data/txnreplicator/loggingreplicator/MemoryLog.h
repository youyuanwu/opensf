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
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ KAllocator& allocator,
                /* [out] */ MemoryLog::SPtr & memoryLogicalLog);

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
            ktl::Awaitable<ktl::StatusCode> CloseAsync(/* [in] */ ktl::CancellationToken const & cancellationToken) override;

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

            ktl::StatusCode CreateReadStream(/* [out] */ Log::ILogicalLogReadStream::SPtr& Stream, /* [in] */ std::int32_t SequentialAccessReadSize) override;
            void SetSequentialAccessReadSize(/* [in] */ Log::ILogicalLogReadStream& LogStream, /* [in] */ std::int32_t SequentialAccessReadSize) override;

            ktl::Awaitable<ktl::StatusCode> ReadAsync(
                /* [out] */ std::int32_t& BytesRead,
                /* [in] */ KBuffer& Buffer,
                /* [in] */ std::uint32_t Offset,
                /* [in] */ std::uint32_t Count,
                /* [in] */ std::uint32_t BytesToRead,
                /* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;

            ktl::StatusCode SeekForRead(/* [in] */ std::int64_t Offset, /* [in] */ Common::SeekOrigin::Enum Origin) override;

            ktl::Awaitable<ktl::StatusCode> AppendAsync(
                /* [in] */ KBuffer const & Buffer,
                /* [in] */ std::int32_t OffsetIntoBuffer,
                /* [in] */ std::uint32_t Count,
                /* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;

            ktl::Awaitable<ktl::StatusCode> FlushWithMarkerAsync(/* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;

            ktl::Awaitable<ktl::StatusCode> FlushAsync(/* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> TruncateHead(/* [in] */ std::int64_t StreamOffset) override;
            ktl::Awaitable<ktl::StatusCode> TruncateTail(/* [in] */ std::int64_t StreamOffset, /* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> WaitCapacityNotificationAsync(/* [in] */ std::uint32_t PercentOfSpaceUsed, /* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> WaitBufferFullNotificationAsync(/* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> ConfigureWritesToOnlyDedicatedLogAsync(/* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> ConfigureWritesToSharedAndDedicatedLogAsync(/* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> QueryLogUsageAsync(/* [out] */ std::uint32_t& PercentUsage, /* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
#pragma endregion

        private:

            MemoryLog(/* [in] */ Data::Utilities::PartitionedReplicaId const & traceId);
            std::uint64_t head_;
            std::uint64_t tail_;

            Utilities::ConcurrentHashTable<std::uint32_t, KBuffer::SPtr>::SPtr chunksSPtr_;
        private:
            // Moves the tail forward by appendSize, allocating a new chunk if necessary. This is not thread-safe
            ktl::StatusCode UpdateTail(/* [in] */ std::uint32_t appendSize);

            // Copies data from the input buffer to the last chunk of the log. Assumes there are no other concurrent writes to the same chunk
            void CopyFromBufferToTailChunk(/* [in] */ KBuffer const & buffer, /* [in] */ std::uint32_t offset, /* [in] */ std::uint32_t count);

            // Reads data from the log into the input buffer. Assumes there are no concurrent writes to the chunks being read
            std::uint32_t InternalRead(/* [in] */ KBuffer & buffer, /* [in] */ std::uint64_t readPosition, /* [in] */ std::uint32_t offset, /* [in] */ std::uint32_t count);

            // Copies data from a single chunk in the log to the input buffer. Assumes there are no concurrent writes to the same chunk
            void CopyToBufferFromChunk(
                /* [in] */ KBuffer & buffer,
                /* [in] */ std::uint32_t offset,
                /* [in] */ std::uint32_t chunkIndex,
                /* [in] */ std::uint32_t chunkStartPosition,
                /* [in] */ std::uint32_t count);

            // Gets the end offset for the chunk the given offset is in
            static std::uint64_t GetChunkEndOffset(std::uint64_t offset);
        };
    }
}