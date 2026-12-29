// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------


#pragma once

#include <atomic>
#include "ILogicalLogReadStream.h"
#include <kfilestream.h>
#include "data/utilities/ReaderWriterAsyncLock.h"

namespace Data
{
    namespace Log
    {
        class FileLogicalLog;

        //
        // Note that FileLogicalLogReadStream is strictly single
        // threaded, that is, only one operation (ReadAsync,
        // WriteAsync, FlushAsync or CloseAsync) can be outstanding at
        // one time. This is a restriction of the underlying
        // KFileStream as well as the delayed initialization
        //
        class FileLogicalLogReadStream 
            : public KObject<FileLogicalLogReadStream>
            , public KShared<FileLogicalLogReadStream>
            , public ILogicalLogReadStream
        {
            K_FORCE_SHARED(FileLogicalLogReadStream)
            K_SHARED_INTERFACE_IMP(KStream)
            K_SHARED_INTERFACE_IMP(ILogicalLogReadStream)
            K_SHARED_INTERFACE_IMP(IDisposable)

            friend FileLogicalLog;
            
        public:
            static ktl::StatusCode Create(
                FileLogicalLogReadStream::SPtr& readStream,
                KBlockFile& logFile,
                FileLogicalLog& fileLogicalLog,
                ktl::io::KFileStream& underlyingStream,
                KAllocator& allocator,
                std::uint32_t allocationTag);

            // assumption: lock is taken outside
            ktl::StatusCode InvalidateForWrite(
                std::int64_t StreamOffset,
                std::int64_t Length);

            ktl::Awaitable<ktl::StatusCode> InvalidateForWriteAsync(
                std::int64_t StreamOffset,
                std::int64_t Length);

            // assumption: lock is taken outside
            ktl::StatusCode InvalidateForTruncate(
                std::int64_t StreamOffset);

            ktl::Awaitable<ktl::StatusCode> InvalidateForTruncateAsync(
                std::int64_t StreamOffset);

        protected:
            ktl::Awaitable<ktl::StatusCode> Initialize();

            //
            // KStream interface
            //
        public:
                
            void Dispose() override;

            ktl::Awaitable<ktl::StatusCode> CloseAsync() override;

            ktl::Awaitable<ktl::StatusCode> ReadAsync(
                KBuffer& Buffer,
                std::uint32_t& BytesRead,
                std::uint32_t Offset,
                std::uint32_t Count) override;

            ktl::Awaitable<ktl::StatusCode> WriteAsync(
                KBuffer const & Buffer,
                std::uint32_t Offset,
                std::uint32_t Count) override;

            ktl::Awaitable<ktl::StatusCode> FlushAsync() override;
            
            std::int64_t GetPosition() const override;
            void SetPosition(std::int64_t Position) override;
            std::int64_t GetLength() const override;

            //
            // Implementation
            //
        private:
            FileLogicalLogReadStream(
                KBlockFile& logFile,
                FileLogicalLog& fileLogicalLog,
                ktl::io::KFileStream& underlyingStream
                );

            ktl::Task DisposeTask();

        private:

            std::atomic<bool> closed_{false};
            static const std::uint32_t defaultLockTimeoutMs_ = 20000;
            KListEntry listEntry_;
            KSharedPtr<FileLogicalLog> fileLogicalLog_;
            ktl::io::KFileStream::SPtr underlyingStream_;
            bool initialized_;
            KBlockFile::SPtr logFile_;
            Data::Utilities::ReaderWriterAsyncLock::SPtr apiLock_;
        };                   
    }
}
