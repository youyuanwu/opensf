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
                /* [in] */ std::uint32_t allocationTag,
                /* [in] */ KAllocator& allocator,
                /* [in] */ LogManager& manager,
                /* [in] */ PhysicalLog& owner,
                /* [in] */ std::int64_t id,
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [out] */ PhysicalLogHandle::SPtr& handle);

            ktl::Awaitable<ktl::StatusCode> OpenAsync(ktl::CancellationToken const & cancellationToken);

            __declspec(property(get = get_Id)) std::int64_t Id;
            std::int64_t get_Id() const { return id_; }

            void Dispose() override;

            void Abort() override;

            ktl::Awaitable<ktl::StatusCode> CloseAsync(ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> CreateAndOpenLogicalLogAsync(
                /* [in] */ KGuid const & logicalLogId,
                /* [in][optional] */ KString::CSPtr & optionalLogStreamAlias,
                /* [in] */ KString const & path,
                /* [in][optional] */ KBuffer::SPtr securityDescriptor,
                /* [in] */ std::int64_t maximumSize,
                /* [in] */ std::uint32_t maximumBlockSize,
                /* [in] */ LogCreationFlags creationFlags,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ ILogicalLog::SPtr& logicalLog) override;

            ktl::Awaitable<ktl::StatusCode> OpenLogicalLogAsync(
                /* [in] */ KGuid const & logicalLogId,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ ILogicalLog::SPtr& logicalLog) override;

            ktl::Awaitable<ktl::StatusCode> DeleteLogicalLogAsync(
                /* [in] */ KGuid const & logicalLogId,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> DeleteLogicalLogOnlyAsync(
                /* [in] */ KGuid const & logicalLogId,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> AssignAliasAsync(
                /* [in] */ KGuid const & logicalLogId,
                /* [in] */ KString const & alias,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> ResolveAliasAsync(
                /* [in] */ KString const & alias,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ KGuid& logicalLogId) override;

            ktl::Awaitable<ktl::StatusCode> RemoveAliasAsync(
                /* [in] */ KString const & alias,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> ReplaceAliasLogsAsync(
                /* [in] */ KString const & sourceLogAliasName,
                /* [in] */ KString const & logAliasName,
                /* [in] */ KString const & backupLogAliasName,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> RecoverAliasLogsAsync(
                /* [in] */ KString const & sourceLogAliasName,
                /* [in] */ KString const & logAliasName,
                /* [in] */ KString const & backupLogAliasName,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ KGuid& logicalLogId) override;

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
                /* [in] */ LogManager& manager,
                /* [in] */ PhysicalLog& owner,
                /* [in] */ std::int64_t id,
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId);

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

