// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        struct IOperationProcessor
        {
            K_SHARED_INTERFACE(IOperationProcessor);
            K_WEAKREF_INTERFACE(IOperationProcessor);

        public:

            virtual RecordProcessingMode::Enum IdentifyProcessingModeForRecord(LogRecordLib::LogRecord const & record) = 0;

            virtual ktl::Awaitable<void> ImmediatelyProcessRecordAsync(
                LogRecordLib::LogRecord & logRecord,
                ktl::StatusCode flushErrorCode,
                RecordProcessingMode::Enum processingMode) = 0;

            virtual void PrepareToProcessLogicalRecord() = 0;

            virtual void PrepareToProcessPhysicalRecord() = 0;

            virtual ktl::Awaitable<void> ProcessLoggedRecordAsync(LogRecordLib::LogRecord & logRecord) = 0;

            virtual void UpdateDispatchingBarrierTask(TxnReplicator::CompletionTask & barrierTask) = 0;

            virtual void Unlock(LogRecordLib::LogicalLogRecord & record) = 0;

            // Notification APIs
            virtual ktl::StatusCode RegisterTransactionChangeHandler(
                TxnReplicator::ITransactionChangeHandler & transactionChangeHandler) noexcept = 0;

            virtual ktl::StatusCode UnRegisterTransactionChangeHandler() noexcept = 0;
        };
    }
}
