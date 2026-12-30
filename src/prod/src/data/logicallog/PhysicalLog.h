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
                /* [in] */ std::uint32_t allocationTag,
                /* [in] */ KAllocator& allocator,
                /* [in] */ LogManager& manager,
                /* [in] */ KGuid const & id,
                /* [in] */ KString const & path,
                /* [in] */ KtlLogContainer& underlyingContainer,
                /* [out] */ PhysicalLog::SPtr& physicalLog);

            ktl::Awaitable<ktl::StatusCode> OpenAsync(/* [in] */ ktl::CancellationToken const & cancellationToken);
            ktl::Awaitable<ktl::StatusCode> CloseAsync(/* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> GetHandle(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ IPhysicalLogHandle::SPtr& physicalLog);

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

            PhysicalLog(/* [in] */ LogManager& manager, /* [in] */ KGuid id, /* [in] */ KString const & path, /* [in] */ KtlLogContainer& underlyingContainer);

            ktl::Awaitable<ktl::StatusCode> OnCloseHandle(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [in] */ PhysicalLogHandle& toClose,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ bool& lastHandleClosed);

            ktl::Awaitable<ktl::StatusCode> OnCloseLogicalLog(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [in] */ LogicalLog& toClose,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ bool& lastHandleClosed);

            ktl::Awaitable<ktl::StatusCode> OnCreateAndOpenLogicalLogAsync(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [in] */ PhysicalLogHandle& owningHandle,
                /* [in] */ KGuid const & logicalLogId,
                /* [in][optional] */ KString::CSPtr & optionalLogStreamAlias,
                /* [in] */ KString const & path,
                /* [in][optional] */ KBuffer::SPtr securityDescriptor,
                /* [in] */ std::int64_t maximumSize,
                /* [in] */ std::uint32_t maximumBlockSize,
                /* [in] */ LogCreationFlags creationFlags,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ ILogicalLog::SPtr& logicalLog);

            ktl::Awaitable<ktl::StatusCode> OnOpenLogicalLogAsync(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [in] */ PhysicalLogHandle& owningHandle,
                /* [in] */ KGuid const & logicalLogId,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ ILogicalLog::SPtr& logicalLog);

            ktl::Awaitable<ktl::StatusCode> OnRemoveAliasAsync(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [in] */ KString const & alias,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> OnReplaceAliasLogsAsync(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [in] */ KString const & sourceLogAliasName,
                /* [in] */ KString const & logAliasName,
                /* [in] */ KString const & backupLogAliasName,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> OnRecoverAliasLogsAsync(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [in] */ KString const & sourceLogAliasName,
                /* [in] */ KString const & logAliasName,
                /* [in] */ KString const & backupLogAliasName,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ KGuid& logicalLogId);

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
