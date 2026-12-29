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
        class PhysicalLog;
        class LogManagerHandle;

        struct LogIdHash
        {
            size_t operator()(KGuid const& id) const { return K_DefaultHashFunction(id); }
        };

        /// <summary>
        /// LogManager implementation
        /// 
        /// The implementation OM for the LogManager class is:
        ///     LogManager which wraps KtlLogManager instance and contains:
        ///         - LogManagerHandle instances which implement ILogManagerHandle
        ///         - PhysicalLog instances which contains:
        ///             - PhysicalLogHandle instances which implement IPhysicalLogHandle
        ///             - LogicalLog instances which implements ILogicalLog
        /// </summary>
        class LogManager 
            : public KAsyncServiceBase
            , public Common::TextTraceComponent<Common::TraceTaskCodes::LogicalLog>
        {
            K_FORCE_SHARED(LogManager)

            friend class LogManagerHandle;
            friend class PhysicalLog;
            friend class PhysicalLogHandle;
            friend class LogicalLog;
            friend class LogTests::LogicalLogTest;
            
        public:

            static ktl::StatusCode Create(KAllocator& allocator, LogManager::SPtr& logManager);

            Common::AsyncOperationSPtr BeginOpen(
                Common::AsyncCallback const & callback,
                Common::AsyncOperationSPtr const & parent,
                ktl::CancellationToken const & cancellationToken,
                KtlLogger::SharedLogSettingsSPtr sharedLogSettings = nullptr,
                KtlLoggerMode ktlLoggerMode = KtlLoggerMode::Default);
            Common::ErrorCode EndOpen(Common::AsyncOperationSPtr const & asyncOperation);

            ktl::Awaitable<ktl::StatusCode> OpenAsync(
                ktl::CancellationToken const & cancellationToken,
                KtlLogger::SharedLogSettingsSPtr sharedLogSettings = nullptr,
                KtlLoggerMode ktlLoggerMode = KtlLoggerMode::Default);

            Common::AsyncOperationSPtr BeginClose(
                Common::AsyncCallback const & callback,
                Common::AsyncOperationSPtr const & parent,
                ktl::CancellationToken const & cancellationToken);
            Common::ErrorCode EndClose(Common::AsyncOperationSPtr const & asyncOperation);

            ktl::Awaitable<ktl::StatusCode> CloseAsync(ktl::CancellationToken const & cancellationToken);

            void Abort();

            ktl::Awaitable<ktl::StatusCode> GetHandle(
                Data::Utilities::PartitionedReplicaId const & prId,
                const opensf::utf16::code_unit* workDirectory,
                ktl::CancellationToken const & cancellationToken,
                ILogManagerHandle::SPtr& handle);

            // Debugging Breadcrumbs - try to catch the corruption during open
            __forceinline void SetBeginOpenStarted()
            {
                KInvariant(openState_ == 0);
                openState_ |= 1;
            }

            __forceinline void SetFabricOpenOperationExecuting()
            {
                KInvariant(openState_ == 1);
                openState_ |= 2;
            }

            __forceinline void SetOpenAsyncStartAwaiting()
            {
                // OpenAsync can happen without BeginOpen
                KInvariant(openState_ == 3 || openState_ == 0);
                openState_ |= 4;
            }

            __forceinline void SetOpenAsyncFinishAwaiting()
            {
                // OpenAsync can happen without BeginOpen
                KInvariant(openState_ == 7 || openState_ == 4);
                openState_ |= 8;
            }

            __forceinline void SetFabricOpenOpenAsyncCompleted()
            {
                KInvariant(openState_ == 15);
                openState_ |= 16;
            }

            __forceinline void SetFabricOpenOperationEnding()
            {
                KInvariant(openState_ == 31);
                openState_ |= 32;
            }

        private:

            // Test Support
            __declspec(property(get = get_IsLoaded)) bool IsLoaded;
            bool get_IsLoaded() const { return ktlLogManager_ != nullptr; }

            __declspec(property(get = get_LogsCount)) std::int32_t LogsCount;
            std::int32_t get_LogsCount() { return static_cast<std::int32_t>(logs_.size()); }

            __declspec(property(get = get_HandlesCount)) std::int32_t HandlesCount;
            std::int32_t get_HandlesCount() { return static_cast<std::int32_t>(handles_.size()); }

            void OnServiceOpen() override;
            ktl::Task OpenTask();
            void OnServiceClose() override;
            ktl::Task CloseTask();

            ktl::Task AbortTask();

            ktl::Awaitable<ktl::StatusCode> OnCloseHandle(
                Data::Utilities::PartitionedReplicaId const & prId,
                ILogManagerHandle& toClose,
                ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> OnCreateAndOpenPhysicalLogAsync(
                Data::Utilities::PartitionedReplicaId const & prId,
                KString const & pathToCommonContainer,
                KGuid const & physicalLogId,
                std::int64_t containerSize,
                std::uint32_t maximumNumberStreams,
                std::uint32_t maximumLogicalLogBlockSize,
                LogCreationFlags creationFlags,
                ktl::CancellationToken const & cancellationToken,
                IPhysicalLogHandle::SPtr& physicalLog);

            ktl::Awaitable<ktl::StatusCode> OnOpenPhysicalLogAsync(
                Data::Utilities::PartitionedReplicaId const & prId,
                KString const & pathToCommonContainer,
                KGuid const & physicalLogId,
                ktl::CancellationToken const & cancellationToken,
                IPhysicalLogHandle::SPtr& physicalLog);

            ktl::Awaitable<ktl::StatusCode> OnDeletePhysicalLogAsync(
                Data::Utilities::PartitionedReplicaId const & prId,
                KString const & pathToCommonPhysicalLog,
                KGuid const & physicalLogId,
                ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> OnPhysicalLogHandleClose(
                Data::Utilities::PartitionedReplicaId const & prId,
                IPhysicalLogHandle& toClose,
                ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> OnLogicalLogClose(
                Data::Utilities::PartitionedReplicaId const & prId,
                ILogicalLog& toClose,
                ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> DeleteLogicalLogAndMaybeDeletePhysicalLog(
                Data::Utilities::PartitionedReplicaId const & prId,
                IPhysicalLogHandle& physicalLogHandle,
                KtlLogContainer& container,
                KString const & containerPath,
                KGuid const & containerId,
                KGuid const & logicalLogId,
                ktl::CancellationToken const & cancellationToken);

        private:

            unsigned short openState_ = 0;

            KAsyncEvent lock_;
            std::unordered_set<std::int32_t> handles_;
            std::unordered_map<KGuid, KSharedPtr<PhysicalLog>, LogIdHash> logs_;
            std::int32_t nextHandleId_;
            KtlLogManager::SPtr ktlLogManager_;
            KtlLogger::SharedLogSettingsSPtr sharedLogSettings_;
            KString::SPtr sharedLogName_;
            KtlLoggerMode ktlLoggerMode_;
        };
    }
}
