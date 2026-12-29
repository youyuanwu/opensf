// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------


#pragma once
#include <mutex>
#include "ILogicalLog.h"
#include "FileLogicalLogReadStream.h"

namespace Data
{
    namespace Log
    {
        class FileLogicalLog 
            : public KObject<FileLogicalLog>
            , public KShared<FileLogicalLog>
            , public ILogicalLog
        {
            K_FORCE_SHARED_WITH_INHERITANCE(FileLogicalLog)
            K_SHARED_INTERFACE_IMP(ILogicalLog)
            K_SHARED_INTERFACE_IMP(IDisposable)

        public:

            static ktl::StatusCode Create(
                KAllocator& allocator,
                FileLogicalLog::SPtr& fileLogicalLog);

            ktl::Awaitable<ktl::StatusCode> OpenAsync(
                KWString& logFileName,
                ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None);
 
            void RemoveReadStreamFromList(FileLogicalLogReadStream& ReadStream);

            void Dispose() override;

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

            ktl::StatusCode CreateReadStream(ILogicalLogReadStream::SPtr& Stream, std::int32_t SequentialAccessReadSize) override;
            void SetSequentialAccessReadSize(ILogicalLogReadStream& LogStream, std::int32_t SequentialAccessReadSize) override;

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

            ktl::Awaitable<ktl::StatusCode> FlushAsync(ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> FlushWithMarkerAsync(ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> TruncateHead(std::int64_t StreamOffset) override;
            ktl::Awaitable<ktl::StatusCode> TruncateTail(std::int64_t StreamOffset, ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> WaitCapacityNotificationAsync(std::uint32_t PercentOfSpaceUsed, ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> WaitBufferFullNotificationAsync(ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> ConfigureWritesToOnlyDedicatedLogAsync(ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> ConfigureWritesToSharedAndDedicatedLogAsync(ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> QueryLogUsageAsync(std::uint32_t& PercentUsage, ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
#pragma endregion

        private:

            ktl::Awaitable<void> InvalidateStreamsForWriteAsync(std::int64_t StreamOffset, std::int64_t Length);
            ktl::Awaitable<void> InvalidateStreamsForTruncateAsync(std::int64_t StreamOffset);
            void AddReadStreamToList(FileLogicalLogReadStream& ReadStream);
            ktl::Awaitable<ktl::StatusCode> InternalFlushWithMarkerAsync();

            ktl::Task AbortTask();

        private:

            static const std::uint32_t defaultLockTimeoutMs_ = 20000;
            static const std::uint32_t cacheSize_ = 128 * 1024; // Buffer size is 128K
            static const std::uint32_t fileExtendSize_ = 4 * 1024 * 1024; // File extend size

        private:

            KBlockFile::SPtr logFile_;
            
            ktl::io::KFileStream::SPtr writeStream_;
            std::int64_t lastFlushStreamOffset_;

            std::mutex readStreamListLock_;
            static const std::uint32_t readStreamListOffset_;
            KNodeList<FileLogicalLogReadStream> readStreamList_;

            Data::Utilities::ReaderWriterAsyncLock::SPtr writeStreamLock_;
        };
    }
}
