// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace Log
    {
        class LogManagerHandle
            : public KAsyncServiceBase
            , public KWeakRefType<LogManagerHandle>
            , public ILogManagerHandle
            , public Data::Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LogicalLog>
        {
            K_FORCE_SHARED(LogManagerHandle)
            K_SHARED_INTERFACE_IMP(ILogManagerHandle)
            K_SHARED_INTERFACE_IMP(IDisposable)

            friend class LogTests::LogTestBase;
            friend class LogTests::LogicalLogTest;

        public:

            static ktl::StatusCode Create(
                /* [in] */ KAllocator& allocator,
                /* [in] */ long id,
                /* [in] */ LogManager& owner,
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [in] */ const opensf::utf16::code_unit* workDirectory,
                /* [out] */ LogManagerHandle::SPtr& handle);

            __declspec(property(get = get_Id)) long Id;
            long get_Id() const { return id_; }

            KtlLoggerMode get_Mode() const override { return owner_->ktlLoggerMode_; }

            ktl::Awaitable<ktl::StatusCode> OpenAsync(/* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> CloseAsync(/* [in] */ ktl::CancellationToken const & cancellationToken) override;

            void Abort() override;

            void Dispose() override;

            ktl::Awaitable<ktl::StatusCode> CreateAndOpenPhysicalLogAsync(
                /* [in] */ KString const & pathToCommonContainer,
                /* [in] */ KGuid const & physicalLogId,
                /* [in] */ std::int64_t containerSize,
                /* [in] */ std::uint32_t maximumNumberStreams,
                /* [in] */ std::uint32_t maximumLogicalLogBlockSize,
                /* [in] */ LogCreationFlags creationFlags,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ IPhysicalLogHandle::SPtr& physicalLog) override;

            ktl::Awaitable<ktl::StatusCode> CreateAndOpenPhysicalLogAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ IPhysicalLogHandle::SPtr& physicalLog) override;

            ktl::Awaitable<ktl::StatusCode> OpenPhysicalLogAsync(
                /* [in] */ KString const & pathToCommonContainer,
                /* [in] */ KGuid const & physicalLogId,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ IPhysicalLogHandle::SPtr& physicalLog) override;

            ktl::Awaitable<ktl::StatusCode> OpenPhysicalLogAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ IPhysicalLogHandle::SPtr& physicalLog) override;

            ktl::Awaitable<ktl::StatusCode> DeletePhysicalLogAsync(
                /* [in] */ KString const & pathToCommonPhysicalLog,
                /* [in] */ KGuid const & physicalLogId,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> DeletePhysicalLogAsync(/* [in] */ ktl::CancellationToken const & cancellationToken) override;

        private:

            FAILABLE
            LogManagerHandle(
                /* [in] */ long id,
                /* [in] */ LogManager& owner,
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [in] */ const opensf::utf16::code_unit* workDirectory);

            void OnServiceOpen() override;
            void OnServiceClose() override;

            ktl::Awaitable<ktl::StatusCode> CreateAndOpenStagingLogAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ IPhysicalLogHandle::SPtr& physicalLog);

            ktl::Awaitable<ktl::StatusCode> OpenStagingLogAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ IPhysicalLogHandle::SPtr& physicalLog);

            ktl::Awaitable<ktl::StatusCode> DeleteStagingLogAsync(/* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Task CloseTask();
            ktl::Task AbortTask();

            LogManager::SPtr owner_;
            const long id_;
            KString::CSPtr stagingLogPath_;
        };
    }
}

