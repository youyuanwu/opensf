// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        //
        // An abstraction for an iterator over log records that are created from a valid physical log reader
        //
        class BackupLogFileAsyncEnumerator
            : public KObject<BackupLogFileAsyncEnumerator>
            , public KShared<BackupLogFileAsyncEnumerator>
            , public Utilities::IAsyncEnumerator<LogRecordLib::LogRecord::SPtr>
        {
            K_FORCE_SHARED(BackupLogFileAsyncEnumerator);
            K_SHARED_INTERFACE_IMP(IDisposable);
            K_SHARED_INTERFACE_IMP(IAsyncEnumerator);

        public: // Statics
            static SPtr Create(
                KWString const & fileName,
                std::uint32_t logRecordCount,
                Utilities::BlockHandle & blockHandle,
                KAllocator & allocator);

        public: // IAsyncEnumerator
            LogRecordLib::LogRecord::SPtr GetCurrent();

            ktl::Awaitable<bool> MoveNextAsync(
                ktl::CancellationToken const & cancellationToken);

            void Reset();

        public: // IDisposable
            void Dispose();

        public:
            ktl::Awaitable<void> CloseAsync();

        private:
            ktl::Awaitable<bool> ReadBlockAsync();

        private: // Constructor
            BackupLogFileAsyncEnumerator(
                KWString const & fileName,
                std::uint32_t logRecordCount,
                Utilities::BlockHandle & blockHandle) noexcept;

        private: // Static constants
            static const std::uint8_t BlockSizeSectionSize = sizeof(std::uint32_t);
            static const std::uint8_t CheckSumSectionSize = sizeof(std::uint64_t);

        private: // Initializer list initialized constants.
            const KWString fileName_;
            const std::uint32_t logRecordCount_;
            const Utilities::BlockHandle::CSPtr blockHandeCSPtr_;
            const LogRecordLib::InvalidLogRecords::SPtr invalidLogRecords_;

        private: // Default initialized values
            std::int32_t currentIndex_ = -1;
            bool isBlockDrained_ = false;
            bool isDisposed_ = false;

        private: // Constructor initialized
            KSharedArray<LogRecordLib::LogRecord::SPtr>::SPtr currentLogRecordsSPtr_;

        private:
            KBlockFile::SPtr fileSPtr_;
            ktl::io::KFileStream::SPtr fileStreamSPtr_;
        };
    }
}
