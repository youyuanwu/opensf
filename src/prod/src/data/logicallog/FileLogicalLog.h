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
                /* [in] */ KAllocator& allocator,
                /* [out] */ FileLogicalLog::SPtr& fileLogicalLog);

            ktl::Awaitable<ktl::StatusCode> OpenAsync(
                /* [in] */ KWString& logFileName,
                /* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None);
 
            void RemoveReadStreamFromList(/* [in] */ FileLogicalLogReadStream& ReadStream);

            void Dispose() override;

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

            ktl::StatusCode CreateReadStream(/* [out] */ ILogicalLogReadStream::SPtr& Stream, /* [in] */ std::int32_t SequentialAccessReadSize) override;
            void SetSequentialAccessReadSize(/* [in] */ ILogicalLogReadStream& LogStream, /* [in] */ std::int32_t SequentialAccessReadSize) override;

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

            ktl::Awaitable<ktl::StatusCode> FlushAsync(/* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> FlushWithMarkerAsync(/* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> TruncateHead(/* [in] */ std::int64_t StreamOffset) override;
            ktl::Awaitable<ktl::StatusCode> TruncateTail(/* [in] */ std::int64_t StreamOffset, /* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> WaitCapacityNotificationAsync(/* [in] */ std::uint32_t PercentOfSpaceUsed, /* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> WaitBufferFullNotificationAsync(/* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> ConfigureWritesToOnlyDedicatedLogAsync(/* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> ConfigureWritesToSharedAndDedicatedLogAsync(/* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
            ktl::Awaitable<ktl::StatusCode> QueryLogUsageAsync(/* [out] */ std::uint32_t& PercentUsage, /* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override;
#pragma endregion

        private:

            ktl::Awaitable<void> InvalidateStreamsForWriteAsync(/* [in] */ std::int64_t StreamOffset, /* [in] */ std::int64_t Length);
            ktl::Awaitable<void> InvalidateStreamsForTruncateAsync(/* [in] */ std::int64_t StreamOffset);
            void AddReadStreamToList(/* [in] */ FileLogicalLogReadStream& ReadStream);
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
