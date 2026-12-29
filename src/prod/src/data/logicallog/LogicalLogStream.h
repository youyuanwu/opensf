// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace Log
    {
        class LogicalLog;

        class LogicalLogStream 
            : public KObject<LogicalLogStream>
            , public KShared<LogicalLogStream>
            , public KWeakRefType<LogicalLogStream>
            , public ILogicalLogReadStream
            , public Data::Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LogicalLog>
        {
            K_FORCE_SHARED(LogicalLogStream)
            K_SHARED_INTERFACE_IMP(ILogicalLogReadStream)
            K_SHARED_INTERFACE_IMP(KStream)
            K_SHARED_INTERFACE_IMP(IDisposable)

            friend class LogicalLog;

        public:

            static ktl::StatusCode Create(
                std::uint32_t allocationTag,
                KAllocator& allocator,
                LogicalLog& parent,
                std::uint16_t interfaceVersion,
                std::int32_t sequentialAccessReadSize,
                std::uint32_t streamArrayIndex,
                Data::Utilities::PartitionedReplicaId const & prId,
                LogicalLogStream::SPtr& stream);

            void InvalidateReadAhead();

            void SetSequentialAccessReadSize(std::int32_t sequentialAccessReadSize);

            std::int64_t GetLength() const override;

            __declspec(property(get = GetCanRead)) bool CanRead;
            bool GetCanRead() const { return true; }

            __declspec(property(get = GetCanSeek)) bool CanSeek;
            bool GetCanSeek() const { return true; }

            __declspec(property(get = GetCanWrite)) bool CanWrite;
            bool GetCanWrite() const { return false; }

            __declspec(property(get = GetPosition, put = SetPosition)) std::int64_t Position;
            std::int64_t GetPosition() const override { return readContext_.ReadLocation; }
            void SetPosition(std::int64_t value) override { Seek(value, Common::SeekOrigin::Begin); }

            void Dispose() override;

            ktl::Awaitable<ktl::StatusCode> CloseAsync() override;

            ktl::Awaitable<ktl::StatusCode> FlushAsync() override;

            // todo: fix Buffer SAL in KStream::ReadAsync
            ktl::Awaitable<ktl::StatusCode> ReadAsync(
                KBuffer& buffer,
                std::uint32_t& bytesRead,
                std::uint32_t offsetIntoBuffer = 0,
                std::uint32_t count = 0) override;

            ktl::Awaitable<ktl::StatusCode> WriteAsync(
                KBuffer const & buffer,
                std::uint32_t offsetIntoBuffer = 0,
                std::uint32_t count = 0) override;

            std::int64_t Seek(
                std::int64_t offset,
                Common::SeekOrigin::Enum seekOrigin);

        private:

            void Cleanup();

            LogicalLogStream(
                LogicalLog& parent,
                std::uint16_t interfaceVersion,
                std::int32_t sequentialAccessReadSize,
                std::uint32_t streamArrayIndex,
                Data::Utilities::PartitionedReplicaId const & prId);

            KSharedPtr<LogicalLog> parent_;
            LogicalLogReadContext readContext_;
            std::int32_t sequentialAccessReadSize_;
            std::uint16_t interfaceVersion_;
            std::uint32_t streamArrayIndex_;
            bool addedToStreamArray_;
        };
    }
}
