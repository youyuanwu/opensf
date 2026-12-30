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
                /* [in] */ std::uint32_t allocationTag,
                /* [in] */ KAllocator& allocator,
                /* [in] */ PhysicalLog& owner,
                /* [in] */ LogManager& manager,
                /* [in] */ std::int64_t owningHandleId,
                /* [in] */ KGuid const & id,
                /* [in] */ KtlLogStream& underlyingStream,
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [out] */ LogicalLog::SPtr& logicalLog);

            ktl::Awaitable<ktl::StatusCode>
            OpenForCreate(/* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode>
            OpenForRecover(/* [in] */ ktl::CancellationToken const & cancellationToken);

            __declspec(property(get = get_Id)) KGuid Id;
            KGuid get_Id() const { return id_; }

            __declspec(property(get = get_OwnerId)) KGuid OwnerId;
            KGuid get_OwnerId() const { return ownerId_; }

            __declspec(property(get = get_OwningHandleId)) std::int64_t OwningHandleId;
            std::int64_t const & get_OwningHandleId() const { return owningHandleId_; }

            // todo: VOID SetWriteDelay(LogWriteFaultInjectionParameters)

            ktl::Awaitable<ktl::StatusCode>
            DelayBeforeFlush(/* [in] */ ktl::CancellationToken const & cancellationToken);

            void Dispose() override;

#pragma region ILogicalLog
            ktl::Awaitable<ktl::StatusCode> CloseAsync(/* [in] */ ktl::CancellationToken const & cancellationToken) override;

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
                /* [out] */ ILogicalLogReadStream::SPtr& stream,
                /* [in] */ std::int32_t sequentialAccessReadSize) override;

            void SetSequentialAccessReadSize(
                /* [in] */ ILogicalLogReadStream& logStream,
                /* [in] */ std::int32_t sequentialAccessReadSize) override;

            ktl::Awaitable<ktl::StatusCode> ReadAsync(
                /* [out] */ std::int32_t& bytesRead,
                /* [in] */ KBuffer& buffer,
                /* [in] */ std::uint32_t offset,
                /* [in] */ std::uint32_t count,
                /* [in] */ std::uint32_t bytesToRead,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::StatusCode SeekForRead(
                /* [in] */ std::int64_t Offset,
                /* [in] */ Common::SeekOrigin::Enum Origin) override;

            ktl::Awaitable<ktl::StatusCode> AppendAsync(
                /* [in] */ KBuffer const & buffer,
                /* [in] */ std::int32_t offsetIntoBuffer,
                /* [in] */ std::uint32_t count,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> FlushAsync(/* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> FlushWithMarkerAsync(/* [in] */ ktl::CancellationToken const & cancellationToken) override;

            // todo: make this not a coroutine once I can change/delete filelogicallog
            ktl::Awaitable<ktl::StatusCode> TruncateHead(/* [in] */ std::int64_t headTruncationPoint) override;

            ktl::Awaitable<ktl::StatusCode> TruncateTail(
                /* [in] */ std::int64_t StreamOffset,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> WaitCapacityNotificationAsync(
                /* [in] */ std::uint32_t PercentOfSpaceUsed,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> WaitBufferFullNotificationAsync(/* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> ConfigureWritesToOnlyDedicatedLogAsync(/* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> ConfigureWritesToSharedAndDedicatedLogAsync(/* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> QueryLogUsageAsync(
                /* [out] */ std::uint32_t& PercentUsage,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;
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
                /* [in] */ PhysicalLog& owner,
                /* [in] */ LogManager& manager,
                /* [in] */ std::int64_t owningHandleId_,
                /* [in] */ KGuid const & id,
                /* [in] */ KtlLogStream& underlyingStream,
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId);

            enum class OpenReason : short { Invalid = -1, Create = 0, Recover = 1};

            ktl::Awaitable<ktl::StatusCode> OpenAsync(OpenReason reason);
            void OnServiceOpen() override;
            ktl::Task OpenTask();

            void OnServiceClose() override;
            ktl::Task CloseTask();

            ktl::Awaitable<ktl::StatusCode>
            OnCreateAsync(/* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode>
            OnRecoverAsync(/* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Task AbortTask();

            ktl::Awaitable<ktl::StatusCode>
            QueryLogStreamRecoveryInfo(
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ KLogicalLogInformation::LogicalLogTailAsnAndHighestOperation& recoveryInfo);

            ktl::Awaitable<ktl::StatusCode>
            QueryLogStreamReadInformation(
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ KLogicalLogInformation::LogicalLogReadInformation& readInformation);

            ktl::Awaitable<ktl::StatusCode>
            QueryDriverBuildInformation(
                /* [in] */ ktl::CancellationToken const &  cancellationToken,
                /* [out] */ KLogicalLogInformation::CurrentBuildInformation& driverBuildInformation);

            void
            QueryUserBuildInformation(/* [out] */ std::uint32_t& buildNumber, /* [out] */ bool& isFreeBuild);

            ktl::Awaitable<ktl::StatusCode>
            QueryLogStreamUsageInternalAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ KLogicalLogInformation::CurrentLogUsageInformation& streamUsageInformation);

            ktl::Awaitable<ktl::StatusCode>
            QueryLogUsageAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ std::uint32_t& percentageLogUsage);

            ktl::Awaitable<ktl::StatusCode>
            QueryLogSizeAndSpaceRemainingInternalAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ std::uint64_t& logSize,
                /* [out] */ std::uint64_t& spaceRemaining);

            ktl::Awaitable<ktl::StatusCode>
            VerifyUserAndDriverBuildMatch();

            ktl::StatusCode
            CreateAndAddLogicalLogStream(
                /* [in] */ std::int32_t sequentialAccessReadSize,
                /* [out] */ LogicalLogStream::SPtr& stream);

            void
            RemoveLogicalLogStream(LogicalLogStream const & stream);

            void
            InvalidateAllReads();

            ktl::StatusCode
            StartBackgroundRead(
                /* [in] */ std::int64_t offset,
                /* [in] */ std::int32_t length,
                /* [out] */ LogicalLogReadTask::SPtr& readTask);

            ktl::Awaitable<ktl::StatusCode>
            GetReadResultsAsync(
                /* [in] */ LogicalLogReadTask& readTask,
                /* [out] */ PhysicalLogStreamReadResults& results);

            ktl::Awaitable<ktl::StatusCode>
            InternalReadAsync(
                /* [in] */ LogicalLogReadContext& readContext,
                /* [in][out] */ KBuffer& buffer,
                /* [in] */ std::int32_t offset,
                /* [in] */ std::int32_t count,
                /* [in] */ std::int32_t bytesToRead,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ ReadAsyncResults& results);

            ktl::Awaitable<ktl::StatusCode>
            InternalFlushAsync(
                /* [in] */ bool isBarrier,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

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
