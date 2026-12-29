// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace Log
    {
        class LogManager;

        class PhysicalLogHandle
            : public KAsyncServiceBase
            , public KWeakRefType<PhysicalLogHandle>
            , public IPhysicalLogHandle
            , public Data::Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LogicalLog>
        {
            K_FORCE_SHARED(PhysicalLogHandle)
            K_SHARED_INTERFACE_IMP(IDisposable)
            K_SHARED_INTERFACE_IMP(IPhysicalLogHandle)

            friend class LogTests::LogicalLogTest;

        public:

            __declspec(property(get = get_OwnerId)) KGuid OwnerId;
            KGuid get_OwnerId() const { return owner_->Id; }

            __declspec(property(get = get_Owner)) PhysicalLog& Owner;
            PhysicalLog& get_Owner() const { return *owner_; }

            static ktl::StatusCode Create(
                std::uint32_t allocationTag,
                KAllocator& allocator,
                LogManager& manager,
                PhysicalLog& owner,
                std::int64_t id,
                Data::Utilities::PartitionedReplicaId const & prId,
                PhysicalLogHandle::SPtr& handle);

            ktl::Awaitable<ktl::StatusCode> OpenAsync(ktl::CancellationToken const & cancellationToken);

            __declspec(property(get = get_Id)) std::int64_t Id;
            std::int64_t get_Id() const { return id_; }

            void Dispose() override;

            void Abort() override;

            ktl::Awaitable<ktl::StatusCode> CloseAsync(ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> CreateAndOpenLogicalLogAsync(
                KGuid const & logicalLogId,
                KString::CSPtr & optionalLogStreamAlias,
                KString const & path,
                KBuffer::SPtr securityDescriptor,
                std::int64_t maximumSize,
                std::uint32_t maximumBlockSize,
                LogCreationFlags creationFlags,
                ktl::CancellationToken const & cancellationToken,
                ILogicalLog::SPtr& logicalLog) override;

            ktl::Awaitable<ktl::StatusCode> OpenLogicalLogAsync(
                KGuid const & logicalLogId,
                ktl::CancellationToken const & cancellationToken,
                ILogicalLog::SPtr& logicalLog) override;

            ktl::Awaitable<ktl::StatusCode> DeleteLogicalLogAsync(
                KGuid const & logicalLogId,
                ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> DeleteLogicalLogOnlyAsync(
                KGuid const & logicalLogId,
                ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> AssignAliasAsync(
                KGuid const & logicalLogId,
                KString const & alias,
                ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> ResolveAliasAsync(
                KString const & alias,
                ktl::CancellationToken const & cancellationToken,
                KGuid& logicalLogId) override;

            ktl::Awaitable<ktl::StatusCode> RemoveAliasAsync(
                KString const & alias,
                ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> ReplaceAliasLogsAsync(
                KString const & sourceLogAliasName,
                KString const & logAliasName,
                KString const & backupLogAliasName,
                ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> RecoverAliasLogsAsync(
                KString const & sourceLogAliasName,
                KString const & logAliasName,
                KString const & backupLogAliasName,
                ktl::CancellationToken const & cancellationToken,
                KGuid& logicalLogId) override;

        private:

            // Test support
            __declspec(property(get = get_IsFunctional)) bool IsFunctional;
            bool get_IsFunctional()
            {
                if (TryAcquireServiceActivity())
                {
                    KFinally([&] { ReleaseServiceActivity(); });
                    return owner_->underlyingContainer_->IsFunctional();
                }
                else
                {
                    return false;
                }
            }

            PhysicalLogHandle(
                LogManager& manager,
                PhysicalLog& owner,
                std::int64_t id,
                Data::Utilities::PartitionedReplicaId const & prId);

            void OnServiceOpen() override;
            void OnServiceClose() override;

            ktl::Task CloseTask();
            ktl::Task AbortTask();

            KSharedPtr<LogManager> manager_;
            KSharedPtr<PhysicalLog> owner_;
            std::int64_t id_;
        };
    }
}

