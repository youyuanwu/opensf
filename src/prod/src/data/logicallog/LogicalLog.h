// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>

#include <atomic>
#include <vector>

namespace Data
{
    namespace Log
    {
        class LogicalLog
            : public KAsyncServiceBase
            , public KWeakRefType<LogicalLog>
            , public ILogicalLog
            , public Data::Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LogicalLog>
        {
            K_FORCE_SHARED(LogicalLog)
            K_SHARED_INTERFACE_IMP(ILogicalLog)
            K_SHARED_INTERFACE_IMP(IDisposable)

            friend class LogicalLogStream;
            friend class LogTests::LogicalLogTest;

        public:

            static ktl::StatusCode Create(
                std::uint32_t allocationTag,
                KAllocator& allocator,
                PhysicalLog& owner,
                LogManager& manager,
                std::int64_t owningHandleId,
                KGuid const & id,
                KtlLogStream& underlyingStream,
                Data::Utilities::PartitionedReplicaId const & prId,
                LogicalLog::SPtr& logicalLog);

            ktl::Awaitable<ktl::StatusCode>
            OpenForCreate(ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode>
            OpenForRecover(ktl::CancellationToken const & cancellationToken);

            __declspec(property(get = get_Id)) KGuid Id;
            KGuid get_Id() const { return id_; }

            __declspec(property(get = get_OwnerId)) KGuid OwnerId;
            KGuid get_OwnerId() const { return ownerId_; }

            __declspec(property(get = get_OwningHandleId)) std::int64_t OwningHandleId;
            std::int64_t const & get_OwningHandleId() const { return owningHandleId_; }

            // todo: VOID SetWriteDelay(LogWriteFaultInjectionParameters)

            ktl::Awaitable<ktl::StatusCode>
            DelayBeforeFlush(ktl::CancellationToken const & cancellationToken);

            void Dispose() override;

#pragma region ILogicalLog
            ktl::Awaitable<ktl::StatusCode> CloseAsync(ktl::CancellationToken const & cancellationToken) override;

            void Abort() override;

            std::int64_t GetLength() const override
            {
                return (nextWritePosition_ - headTruncationPoint_) - 1;
            }

            std::int64_t GetWritePosition() const override
            {
                return nextWritePosition_;
            }

            std::int64_t GetReadPosition() const override
            {
                return readContext_.ReadLocation;
            }

            std::int64_t GetHeadTruncationPosition() const override
            {
                return headTruncationPoint_;
            }

            std::int64_t GetMaximumBlockSize() const override
            {
                //
                // Maximum size that can be written is the Maximum IO buffer size plus the leftover room
                // in the metadata header
                //
                return maxBlockSize_ - recordOverhead_;
            }

            std::uint32_t GetMetadataBlockHeaderSize() const override
            {
                return blockMetadataSize_;
            }

            std::uint64_t GetSize() const override
            {
                return logSize_;
            }

            std::uint64_t GetSpaceRemaining() const override
            {
                return logSpaceRemaining_;
            }

            ktl::StatusCode CreateReadStream(
                ILogicalLogReadStream::SPtr& stream,
                std::int32_t sequentialAccessReadSize) override;

            void SetSequentialAccessReadSize(
                ILogicalLogReadStream& logStream,
                std::int32_t sequentialAccessReadSize) override;

            ktl::Awaitable<ktl::StatusCode> ReadAsync(
                std::int32_t& bytesRead,
                KBuffer& buffer,
                std::uint32_t offset,
                std::uint32_t count,
                std::uint32_t bytesToRead,
                ktl::CancellationToken const & cancellationToken) override;

            ktl::StatusCode SeekForRead(
                std::int64_t Offset,
                Common::SeekOrigin::Enum Origin) override;

            ktl::Awaitable<ktl::StatusCode> AppendAsync(
                KBuffer const & buffer,
                std::int32_t offsetIntoBuffer,
                std::uint32_t count,
                ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> FlushAsync(ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> FlushWithMarkerAsync(ktl::CancellationToken const & cancellationToken) override;

            // todo: make this not a coroutine once I can change/delete filelogicallog
            ktl::Awaitable<ktl::StatusCode> TruncateHead(std::int64_t headTruncationPoint) override;

            ktl::Awaitable<ktl::StatusCode> TruncateTail(
                std::int64_t StreamOffset,
                ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> WaitCapacityNotificationAsync(
                std::uint32_t PercentOfSpaceUsed,
                ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> WaitBufferFullNotificationAsync(ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> ConfigureWritesToOnlyDedicatedLogAsync(ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> ConfigureWritesToSharedAndDedicatedLogAsync(ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> QueryLogUsageAsync(
                std::uint32_t& PercentUsage,
                ktl::CancellationToken const & cancellationToken) override;
#pragma endregion

        private:

            // Test support
            bool GetIsFunctional() override
            {
                if (TryAcquireServiceActivity())
                {
                    KFinally([&] { ReleaseServiceActivity(); });
                    return underlyingStream_->IsFunctional();
                }
                else
                {
                    return false;
                }
            }

            FAILABLE
            LogicalLog::LogicalLog(
                PhysicalLog& owner,
                LogManager& manager,
                std::int64_t owningHandleId_,
                KGuid const & id,
                KtlLogStream& underlyingStream,
                Data::Utilities::PartitionedReplicaId const & prId);

            enum class OpenReason : short { Invalid = -1, Create = 0, Recover = 1};

            ktl::Awaitable<ktl::StatusCode> OpenAsync(OpenReason reason);
            void OnServiceOpen() override;
            ktl::Task OpenTask();

            void OnServiceClose() override;
            ktl::Task CloseTask();

            ktl::Awaitable<ktl::StatusCode>
            OnCreateAsync(ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode>
            OnRecoverAsync(ktl::CancellationToken const & cancellationToken);

            ktl::Task AbortTask();

            ktl::Awaitable<ktl::StatusCode>
            QueryLogStreamRecoveryInfo(
                ktl::CancellationToken const & cancellationToken,
                KLogicalLogInformation::LogicalLogTailAsnAndHighestOperation& recoveryInfo);

            ktl::Awaitable<ktl::StatusCode>
            QueryLogStreamReadInformation(
                ktl::CancellationToken const & cancellationToken,
                KLogicalLogInformation::LogicalLogReadInformation& readInformation);

            ktl::Awaitable<ktl::StatusCode>
            QueryDriverBuildInformation(
                ktl::CancellationToken const &  cancellationToken,
                KLogicalLogInformation::CurrentBuildInformation& driverBuildInformation);

            void
            QueryUserBuildInformation(std::uint32_t& buildNumber, bool& isFreeBuild);

            ktl::Awaitable<ktl::StatusCode>
            QueryLogStreamUsageInternalAsync(
                ktl::CancellationToken const & cancellationToken,
                KLogicalLogInformation::CurrentLogUsageInformation& streamUsageInformation);

            ktl::Awaitable<ktl::StatusCode>
            QueryLogUsageAsync(
                ktl::CancellationToken const & cancellationToken,
                std::uint32_t& percentageLogUsage);

            ktl::Awaitable<ktl::StatusCode>
            QueryLogSizeAndSpaceRemainingInternalAsync(
                ktl::CancellationToken const & cancellationToken,
                std::uint64_t& logSize,
                std::uint64_t& spaceRemaining);

            ktl::Awaitable<ktl::StatusCode>
            VerifyUserAndDriverBuildMatch();

            ktl::StatusCode
            CreateAndAddLogicalLogStream(
                std::int32_t sequentialAccessReadSize,
                LogicalLogStream::SPtr& stream);

            void
            RemoveLogicalLogStream(LogicalLogStream const & stream);

            void
            InvalidateAllReads();

            ktl::StatusCode
            StartBackgroundRead(
                std::int64_t offset,
                std::int32_t length,
                LogicalLogReadTask::SPtr& readTask);

            ktl::Awaitable<ktl::StatusCode>
            GetReadResultsAsync(
                LogicalLogReadTask& readTask,
                PhysicalLogStreamReadResults& results);

            ktl::Awaitable<ktl::StatusCode>
            InternalReadAsync(
                LogicalLogReadContext& readContext,
                KBuffer& buffer,
                std::int32_t offset,
                std::int32_t count,
                std::int32_t bytesToRead,
                ktl::CancellationToken const & cancellationToken,
                ReadAsyncResults& results);

            ktl::Awaitable<ktl::StatusCode>
            InternalFlushAsync(
                bool isBarrier,
                ktl::CancellationToken const & cancellationToken);

            KGuid const id_;
            KGuid const ownerId_;
            KSharedPtr<LogManager> manager_;
            std::int64_t const owningHandleId_;
            KtlLogStream::SPtr underlyingStream_;
            std::uint32_t const blockMetadataSize_;
            LogicalLogBuffer::SPtr writeBuffer_;

            LogicalLogReadContext readContext_;  // does this need to be a pointer type for atomic assignment/read?  it doesn't seem threadsafe...

            std::vector<LogicalLogReadTask::SPtr> readTasks_;
            std::mutex readTasksLock_;
            std::vector<KWeakRef<LogicalLogStream>::SPtr> streams_;
            std::mutex streamsLock_;

            std::atomic<bool> internalFlushInProgress_{false};

            // Recoverable stream state
            std::int64_t nextWritePosition_;
            std::int64_t nextOperationNumber_;
            std::uint32_t maxBlockSize_;
            std::int64_t headTruncationPoint_;
            std::uint32_t maximumReadRecordSize_;
            std::int64_t recordOverhead_;
            std::uint16_t interfaceVersion_;
            std::uint64_t logSize_;
            std::uint64_t logSpaceRemaining_;

            Common::Random randomGenerator_;
            // todo LogWriteFaultInjectionParameters logWriteFaultInjectionParameters

            OpenReason openReason_;
        };
    }
}
