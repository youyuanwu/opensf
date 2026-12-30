// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>

namespace Data
{
    namespace LoggingReplicator
    {
        //
        // Used by the ILogRecordsDispatcher to dispatch records that get logged
        //
        class PhysicalLogWriterCallbackManager final
            : public Utilities::IDisposable
            , public KObject<PhysicalLogWriterCallbackManager>
            , public KShared<PhysicalLogWriterCallbackManager>
            , public KThreadPool::WorkItem
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LR>
        {
            K_FORCE_SHARED(PhysicalLogWriterCallbackManager)
            K_SHARED_INTERFACE_IMP(IDisposable)

        public:
            static PhysicalLogWriterCallbackManager::SPtr Create(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ KAllocator & allocator);

            __declspec(property(get = get_FlushedPsn, put = set_FlushedPsn)) std::int64_t FlushedPsn;
            std::int64_t const get_FlushedPsn() const
            {
                return flushedPsn_;
            }

            void set_FlushedPsn(std::int64_t value)
            {
                flushedPsn_ = value;
            }

            __declspec(property(get = get_FlushCallbackProcessor, put = set_FlushCallbackProcessor)) IFlushCallbackProcessor::SPtr FlushCallbackProcessor;
            IFlushCallbackProcessor::SPtr get_FlushCallbackProcessor()
            {
                IFlushCallbackProcessor::SPtr lock = flushCallbackProcessor_->TryGetTarget();
                return lock;
            }
            void set_FlushCallbackProcessor(IFlushCallbackProcessor & processor)
            {
                ktl::StatusCode status = processor.GetWeakIfRef(flushCallbackProcessor_);
                ASSERT_IFNOT(ktl::status::succeeded(status), "Failed to get weak ref to flush callback processor in PhysicalLogWriterCallbackManager");
            }

            void Dispose() override;

            //
            // Invoked by the physical log writer to process the records that were flushed to disk
            //
            void ProcessFlushedRecords(/* [in] */ LoggedRecords const & flushedRecords);

        private:

            PhysicalLogWriterCallbackManager(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId);

            void Execute();

            void TraceLoggingException(
                /* [in] */ LogRecordLib::LogRecord const & record,
                /* [in] */ ktl::StatusCode logError);

            bool isDisposed_;

            std::mutex callbackLock_;
            bool isCallingback_;
            KSharedArray<LoggedRecords::CSPtr>::SPtr loggedRecordsArray_;
            KSharedArray<LoggedRecords::CSPtr>::SPtr recordsToCallback_;
            KWeakRef<IFlushCallbackProcessor>::SPtr flushCallbackProcessor_;
            std::int64_t flushedPsn_;
        };
    }
}
