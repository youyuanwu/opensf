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

            static ktl::StatusCode Create(/* [in] */ KAllocator& allocator, /* [out] */ LogManager::SPtr& logManager);

            Common::AsyncOperationSPtr BeginOpen(
                /* [in] */ Common::AsyncCallback const & callback,
                /* [in] */ Common::AsyncOperationSPtr const & parent,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [in][optional] */ KtlLogger::SharedLogSettingsSPtr sharedLogSettings = nullptr,
                /* [in][optional] */ KtlLoggerMode ktlLoggerMode = KtlLoggerMode::Default);
            Common::ErrorCode EndOpen(/* [in] */ Common::AsyncOperationSPtr const & asyncOperation);

            ktl::Awaitable<ktl::StatusCode> OpenAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [in][optional] */ KtlLogger::SharedLogSettingsSPtr sharedLogSettings = nullptr,
                /* [in][optional] */ KtlLoggerMode ktlLoggerMode = KtlLoggerMode::Default);

            Common::AsyncOperationSPtr BeginClose(
                /* [in] */ Common::AsyncCallback const & callback,
                /* [in] */ Common::AsyncOperationSPtr const & parent,
                /* [in] */ ktl::CancellationToken const & cancellationToken);
            Common::ErrorCode EndClose(/* [in] */ Common::AsyncOperationSPtr const & asyncOperation);

            ktl::Awaitable<ktl::StatusCode> CloseAsync(/* [in] */ ktl::CancellationToken const & cancellationToken);

            void Abort();

            ktl::Awaitable<ktl::StatusCode> GetHandle(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [in] */ const opensf::utf16::code_unit* workDirectory,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ ILogManagerHandle::SPtr& handle);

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
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [in] */ ILogManagerHandle& toClose,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> OnCreateAndOpenPhysicalLogAsync(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [in] */ KString const & pathToCommonContainer,
                /* [in] */ KGuid const & physicalLogId,
                /* [in] */ std::int64_t containerSize,
                /* [in] */ std::uint32_t maximumNumberStreams,
                /* [in] */ std::uint32_t maximumLogicalLogBlockSize,
                /* [in] */ LogCreationFlags creationFlags,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ IPhysicalLogHandle::SPtr& physicalLog);

            ktl::Awaitable<ktl::StatusCode> OnOpenPhysicalLogAsync(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [in] */ KString const & pathToCommonContainer,
                /* [in] */ KGuid const & physicalLogId,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ IPhysicalLogHandle::SPtr& physicalLog);

            ktl::Awaitable<ktl::StatusCode> OnDeletePhysicalLogAsync(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [in] */ KString const & pathToCommonPhysicalLog,
                /* [in] */ KGuid const & physicalLogId,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> OnPhysicalLogHandleClose(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [in] */ IPhysicalLogHandle& toClose,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> OnLogicalLogClose(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [in] */ ILogicalLog& toClose,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> DeleteLogicalLogAndMaybeDeletePhysicalLog(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
                /* [in] */ IPhysicalLogHandle& physicalLogHandle,
                /* [in] */ KtlLogContainer& container,
                /* [in] */ KString const & containerPath,
                /* [in] */ KGuid const & containerId,
                /* [in] */ KGuid const & logicalLogId,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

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
