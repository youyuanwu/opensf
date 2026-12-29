// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <unordered_map>
#include <unordered_set>

namespace Data
{
    namespace Log
    {
        class LogManager;
        class PhysicalLogHandle;
        class LogicalLog;

        class PhysicalLog
            : public KAsyncServiceBase
            , public Common::TextTraceComponent<Common::TraceTaskCodes::LogicalLog>
        {
            K_FORCE_SHARED(PhysicalLog)

            friend class PhysicalLogHandle;
            friend class LogManager;
            friend class LogTests::LogicalLogTest;

        public:

            static ktl::StatusCode Create(
                std::uint32_t allocationTag,
                KAllocator& allocator,
                LogManager& manager,
                KGuid const & id,
                KString const & path,
                KtlLogContainer& underlyingContainer,
                PhysicalLog::SPtr& physicalLog);

            ktl::Awaitable<ktl::StatusCode> OpenAsync(ktl::CancellationToken const & cancellationToken);
            ktl::Awaitable<ktl::StatusCode> CloseAsync(ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> GetHandle(
                Data::Utilities::PartitionedReplicaId const & prId,
                ktl::CancellationToken const & cancellationToken,
                IPhysicalLogHandle::SPtr& physicalLog);

            __declspec(property(get = get_Id)) KGuid Id;
            KGuid get_Id() const { return id_; }

        private:

            // Test Support
            __declspec(property(get = get_HandlesCount)) std::int32_t HandlesCount;
            std::int32_t get_HandlesCount() { return static_cast<std::int32_t>(handles_.size()); }

            __declspec(property(get = get_LogsCount)) std::int32_t LogsCount;
            std::int32_t get_LogsCount() { return static_cast<std::int32_t>(logicalLogs_.size()); }

            //__declspec(property(get = get_IsFunctional)) BOOLEAN IsFunctional;
            //BOOLEAN get_IsFunctional() { return underlyingContainer_->IsFunctional(); }

            void OnServiceOpen() override;

            PhysicalLog(LogManager& manager, KGuid id, KString const & path, KtlLogContainer& underlyingContainer);

            ktl::Awaitable<ktl::StatusCode> OnCloseHandle(
                Data::Utilities::PartitionedReplicaId const & prId,
                PhysicalLogHandle& toClose,
                ktl::CancellationToken const & cancellationToken,
                bool& lastHandleClosed);

            ktl::Awaitable<ktl::StatusCode> OnCloseLogicalLog(
                Data::Utilities::PartitionedReplicaId const & prId,
                LogicalLog& toClose,
                ktl::CancellationToken const & cancellationToken,
                bool& lastHandleClosed);

            ktl::Awaitable<ktl::StatusCode> OnCreateAndOpenLogicalLogAsync(
                Data::Utilities::PartitionedReplicaId const & prId,
                PhysicalLogHandle& owningHandle,
                KGuid const & logicalLogId,
                KString::CSPtr & optionalLogStreamAlias,
                KString const & path,
                KBuffer::SPtr securityDescriptor,
                std::int64_t maximumSize,
                std::uint32_t maximumBlockSize,
                LogCreationFlags creationFlags,
                ktl::CancellationToken const & cancellationToken,
                ILogicalLog::SPtr& logicalLog);

            ktl::Awaitable<ktl::StatusCode> OnOpenLogicalLogAsync(
                Data::Utilities::PartitionedReplicaId const & prId,
                PhysicalLogHandle& owningHandle,
                KGuid const & logicalLogId,
                ktl::CancellationToken const & cancellationToken,
                ILogicalLog::SPtr& logicalLog);

            ktl::Awaitable<ktl::StatusCode> OnRemoveAliasAsync(
                Data::Utilities::PartitionedReplicaId const & prId,
                KString const & alias,
                ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> OnReplaceAliasLogsAsync(
                Data::Utilities::PartitionedReplicaId const & prId,
                KString const & sourceLogAliasName,
                KString const & logAliasName,
                KString const & backupLogAliasName,
                ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> OnRecoverAliasLogsAsync(
                Data::Utilities::PartitionedReplicaId const & prId,
                KString const & sourceLogAliasName,
                KString const & logAliasName,
                KString const & backupLogAliasName,
                ktl::CancellationToken const & cancellationToken,
                KGuid& logicalLogId);

            KSharedPtr<LogManager> const manager_;
            std::int64_t nextHandleId_;
            KAsyncEvent lock_;
            KGuid const id_;
            KString::CSPtr path_;
            KtlLogContainer::SPtr const underlyingContainer_;
            std::unordered_map<KGuid, LogicalLogInfo, LogIdHash> logicalLogs_;
            std::unordered_set<std::int64_t> handles_;
        };
    }
}
