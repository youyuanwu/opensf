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
                KAllocator& allocator,
                long id,
                LogManager& owner,
                Data::Utilities::PartitionedReplicaId const & prId,
                const opensf::utf16::code_unit* workDirectory,
                LogManagerHandle::SPtr& handle);

            __declspec(property(get = get_Id)) long Id;
            long get_Id() const { return id_; }

            KtlLoggerMode get_Mode() const override { return owner_->ktlLoggerMode_; }

            ktl::Awaitable<ktl::StatusCode> OpenAsync(ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> CloseAsync(ktl::CancellationToken const & cancellationToken) override;

            void Abort() override;

            void Dispose() override;

            ktl::Awaitable<ktl::StatusCode> CreateAndOpenPhysicalLogAsync(
                KString const & pathToCommonContainer,
                KGuid const & physicalLogId,
                std::int64_t containerSize,
                std::uint32_t maximumNumberStreams,
                std::uint32_t maximumLogicalLogBlockSize,
                LogCreationFlags creationFlags,
                ktl::CancellationToken const & cancellationToken,
                IPhysicalLogHandle::SPtr& physicalLog) override;

            ktl::Awaitable<ktl::StatusCode> CreateAndOpenPhysicalLogAsync(
                ktl::CancellationToken const & cancellationToken,
                IPhysicalLogHandle::SPtr& physicalLog) override;

            ktl::Awaitable<ktl::StatusCode> OpenPhysicalLogAsync(
                KString const & pathToCommonContainer,
                KGuid const & physicalLogId,
                ktl::CancellationToken const & cancellationToken,
                IPhysicalLogHandle::SPtr& physicalLog) override;

            ktl::Awaitable<ktl::StatusCode> OpenPhysicalLogAsync(
                ktl::CancellationToken const & cancellationToken,
                IPhysicalLogHandle::SPtr& physicalLog) override;

            ktl::Awaitable<ktl::StatusCode> DeletePhysicalLogAsync(
                KString const & pathToCommonPhysicalLog,
                KGuid const & physicalLogId,
                ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> DeletePhysicalLogAsync(ktl::CancellationToken const & cancellationToken) override;

        private:

            FAILABLE
            LogManagerHandle(
                long id,
                LogManager& owner,
                Data::Utilities::PartitionedReplicaId const & prId,
                const opensf::utf16::code_unit* workDirectory);

            void OnServiceOpen() override;
            void OnServiceClose() override;

            ktl::Awaitable<ktl::StatusCode> CreateAndOpenStagingLogAsync(
                ktl::CancellationToken const & cancellationToken,
                IPhysicalLogHandle::SPtr& physicalLog);

            ktl::Awaitable<ktl::StatusCode> OpenStagingLogAsync(
                ktl::CancellationToken const & cancellationToken,
                IPhysicalLogHandle::SPtr& physicalLog);

            ktl::Awaitable<ktl::StatusCode> DeleteStagingLogAsync(ktl::CancellationToken const & cancellationToken);

            ktl::Task CloseTask();
            ktl::Task AbortTask();

            LogManager::SPtr owner_;
            const long id_;
            KString::CSPtr stagingLogPath_;
        };
    }
}

