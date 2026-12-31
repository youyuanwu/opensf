// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "RecoveryTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::LoggingReplicator;
using namespace Data::LogRecordLib;
using namespace TxnReplicator;
using namespace Data::Utilities;

Common::StringLiteral const TraceComponent("TransactionManager");
Common::TimeSpan const TransactionManager::ConfigUpdateIntervalInSeconds = Common::TimeSpan::FromSeconds(30);

TransactionManager::TransactionManager(
    /* [in] */ PartitionedReplicaId const & traceId,
    /* [in] */ RecoveredOrCopiedCheckpointState const & recoveredOrCopiedCheckpointLsn,
    /* [in] */ TransactionMap & transactionMap,
    /* [in] */ CheckpointManager & checkpointManager,
    /* [in] */ ReplicatedLogManager & replicatedLogManager,
    /* [in] */ OperationProcessor & operationProcessor,
    /* [in] */ InvalidLogRecords & invalidLogRecords,
    /* [in] */ TRInternalSettingsSPtr const & transactionalReplicatorConfig,
    /* [in] */ TRPerformanceCountersSPtr const & perfCounters)
    : KObject()
    , KShared()
    , PartitionedReplicaTraceComponent(traceId)
    , transactionalReplicatorConfig_(transactionalReplicatorConfig)
    , configUpdateStopWatch_(Common::Stopwatch())
    , recoveredOrCopiedCheckpointState_(&recoveredOrCopiedCheckpointLsn)
    , transactionMap_(&transactionMap)
    , checkpointManager_(&checkpointManager)
    , replicatedLogManager_(&replicatedLogManager)
    , operationProcessor_(&operationProcessor)
    , invalidLogRecords_(&invalidLogRecords)
    , perfCounters_(perfCounters)
{
    EventSource::Events->Ctor(
        TracePartitionId,
        ReplicaId,
        L"TransactionManager",
        reinterpret_cast<std::uintptr_t>(this));

    configUpdateStopWatch_.Start();
}

TransactionManager::~TransactionManager()
{
    EventSource::Events->Dtor(
        TracePartitionId,
        ReplicaId,
        L"TransactionManager",
        reinterpret_cast<std::uintptr_t>(this));
}

TransactionManager::SPtr TransactionManager::Create(
    /* [in] */ PartitionedReplicaId const & traceId,
    /* [in] */ RecoveredOrCopiedCheckpointState const & recoveredOrCopiedCheckpointLsn,
    /* [in] */ TransactionMap & transactionMap,
    /* [in] */ CheckpointManager & checkpointManager,
    /* [in] */ ReplicatedLogManager & replicatedLogManager,
    /* [in] */ OperationProcessor & operationProcessor,
    /* [in] */ InvalidLogRecords & invalidLogRecords,
    /* [in] */ TRInternalSettingsSPtr const & transactionalReplicatorConfig,
    /* [in] */ TRPerformanceCountersSPtr const & perfCounters,
    /* [in] */ KAllocator & allocator)
{
    TransactionManager * pointer = _new(TRANSACTIONMANAGER_TAG, allocator) TransactionManager(
        traceId,
        recoveredOrCopiedCheckpointLsn,
        transactionMap,
        checkpointManager,
        replicatedLogManager,
        operationProcessor,
        invalidLogRecords,
        transactionalReplicatorConfig,
        perfCounters);

    THROW_ON_ALLOCATION_FAILURE(pointer);

    return TransactionManager::SPtr(pointer);
}

void TransactionManager::CreateTransactionState(
    /* [in] */ Epoch const & tailEpoch,
    /* [in] */ TransactionLogRecord & record) noexcept
{
    TransactionLogRecord::SPtr recordSPtr = &record;

    switch(recordSPtr->RecordType)
    {
    case LogRecordType::Enum::BeginTransaction:
    {
        BeginTransactionOperationLogRecord::SPtr beginTxRecord = dynamic_cast<BeginTransactionOperationLogRecord *>(recordSPtr.RawPtr());
        ASSERT_IF(
            beginTxRecord == nullptr,
            "{0}: Unexpected dynamic cast failure",
            TraceId);

        perfCounters_->BeginTransactionOperationRate.Increment();

        if (beginTxRecord->IsSingleOperationTransaction)
        {
            perfCounters_->CommitTransactionRate.Increment();

            EventSource::Events->AcceptSingleOperationTransaction(
                TracePartitionId,
                ReplicaId,
                beginTxRecord->BaseTransaction.TransactionId,
                recordSPtr->Lsn);
        }
        else
        {
            EventSource::Events->AcceptBeginTransaction(
                TracePartitionId,
                ReplicaId,
                beginTxRecord->BaseTransaction.TransactionId,
                recordSPtr->Lsn);
        }

        beginTxRecord->RecordEpoch = tailEpoch;
        transactionMap_->CreateTransaction(*beginTxRecord);

        break;
    }

    case LogRecordType::Enum::Operation: 
    {
        OperationLogRecord::SPtr dataRecord = dynamic_cast<OperationLogRecord *>(recordSPtr.RawPtr());
        ASSERT_IF(
            dataRecord == nullptr,
            "{0}: Unexpected dynamic cast failure",
            TraceId);

        if (dataRecord->BaseTransaction.IsAtomicOperation || dataRecord->IsRedoOnly)
        {
            perfCounters_->AtomicOperationRate.Increment();

            EventSource::Events->AcceptAtomicOperation(
                TracePartitionId,
                ReplicaId,
                dataRecord->BaseTransaction.TransactionId,
                recordSPtr->Lsn,
                dataRecord->IsRedoOnly);
        }
        else
        {
            perfCounters_->AddOperationRate.Increment();

            EventSource::Events->AcceptOperation(
                TracePartitionId,
                ReplicaId,
                dataRecord->BaseTransaction.TransactionId,
                recordSPtr->Lsn);
        }

        transactionMap_->AddOperation(*dataRecord);

        ASSERT_IFNOT(
            dataRecord->IsEnlistedTransaction ||
            dataRecord->Lsn <= recoveredOrCopiedCheckpointState_->Lsn,
            "{0}: Invalid op xact log record - lsn: {1}, recoverd or copied checkpoint lsn: {2}, enlisted: {3}",
            TraceId,
            dataRecord->Lsn,
            recoveredOrCopiedCheckpointState_->Lsn,
            dataRecord->IsEnlistedTransaction);

        break;
    }
    case LogRecordType::Enum::EndTransaction:
    {
        EndTransactionLogRecord::SPtr endTxRecord = dynamic_cast<EndTransactionLogRecord *>(recordSPtr.RawPtr());
        ASSERT_IF(
            endTxRecord == nullptr,
            "{0}: Unexpected dynamic cast failure",
            TraceId);

        if (endTxRecord->IsCommitted)
        {
            perfCounters_->CommitTransactionRate.Increment();
        }
        else 
        {
            perfCounters_->AbortTransactionRate.Increment();
        }

        EventSource::Events->AcceptEndTransaction(
            TracePartitionId,
            ReplicaId,
            endTxRecord->BaseTransaction.TransactionId,
            recordSPtr->Lsn,
            endTxRecord->IsCommitted);

        transactionMap_->CompleteTransaction(*endTxRecord);

        ASSERT_IFNOT(
            endTxRecord->IsEnlistedTransaction ||
            endTxRecord->Lsn <= recoveredOrCopiedCheckpointState_->Lsn,
            "{0}: Invalid end xact log record - lsn: {1}, recoverd or copied checkpoint lsn: {2}, enlisted: {3}",
            TraceId,
            endTxRecord->Lsn,
            recoveredOrCopiedCheckpointState_->Lsn,
            endTxRecord->IsEnlistedTransaction);

        break;
    }
    default: 
        
        ASSERT_IFNOT(
            false,
            "{0}: CreateTransactionState | Invalid record type {0}",
            TraceId,
            record.RecordType);
        break;
    }
}

Awaitable<ktl::StatusCode> TransactionManager::AbortTransactionAsync(
    /* [in] */ Transaction & transaction,
    /* [out] */ std::int64_t & abortLsn) noexcept
{
    abortLsn = Constants::InvalidLsn;

    EndTransactionLogRecord::SPtr result;
    ktl::StatusCode status = co_await EndTransactionAsync(transaction, false, true, result);

    CO_RETURN_ON_FAILURE(status);

    abortLsn = result->Lsn;

    co_return status;
}

ktl::StatusCode TransactionManager::AddOperation(
    /* [in] */ Transaction & transaction,
    /* [in][optional] */ OperationData const * const metaData,
    /* [in][optional] */ OperationData const * const undo,
    /* [in][optional] */ OperationData const * const redo,
    /* [in][optional] */ OperationContext const * const operationContext) noexcept
{
    OperationLogRecord::SPtr record = OperationLogRecord::Create(
        transaction,
        metaData,
        undo,
        redo,
        operationContext,
        *invalidLogRecords_->Inv_PhysicalLogRecord,
        *invalidLogRecords_->Inv_TransactionLogRecord,
        GetThisAllocator());
    
    ktl::StatusCode status = ReplicateAndLogLogicalRecord(*record);

    RETURN_ON_FAILURE(status);

    ProcessLogicalRecordOnPrimary(*record);

    return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> TransactionManager::AddOperationAsync(
    /* [in] */ AtomicOperation & atomicOperation,
    /* [in][optional] */ OperationData const * const metaData,
    /* [in][optional] */ OperationData const * const undo,
    /* [in][optional] */ OperationData const * const redo,
    /* [in][optional] */ OperationContext const * const operationContext,
    /* [out] */ std::int64_t & commitLsn) noexcept
{
    commitLsn = Constants::InvalidLsn;

    OperationLogRecord::SPtr record = OperationLogRecord::Create(
        atomicOperation,
        metaData,
        undo,
        redo,
        operationContext,
        *invalidLogRecords_->Inv_PhysicalLogRecord,
        *invalidLogRecords_->Inv_TransactionLogRecord,
        GetThisAllocator());

    ktl::StatusCode status = ReplicateAndLogLogicalRecord(*record);

    CO_RETURN_ON_FAILURE(status);

    status = co_await ProcessLogicalRecordOnPrimaryAsync(*record);

    if (ktl::status::succeeded(status))
    {
        commitLsn = record->Lsn;
    }

    co_return status;
}

Awaitable<ktl::StatusCode> TransactionManager::AddOperationAsync(
    /* [in] */ AtomicRedoOperation & atomicRedoOperation,
    /* [in][optional] */ OperationData const * const metaData,
    /* [in][optional] */ OperationData const * const redo,
    /* [in][optional] */ OperationContext const * const operationContext,
    /* [out] */ std::int64_t & commitLsn) noexcept
{
    commitLsn = Constants::InvalidLsn;

    OperationLogRecord::SPtr record = OperationLogRecord::Create(
        atomicRedoOperation,
        metaData,
        redo,
        operationContext,
        *invalidLogRecords_->Inv_PhysicalLogRecord,
        *invalidLogRecords_->Inv_TransactionLogRecord,
        GetThisAllocator());

    ktl::StatusCode status = ReplicateAndLogLogicalRecord(*record);
    
    CO_RETURN_ON_FAILURE(status);

    status = co_await ProcessLogicalRecordOnPrimaryAsync(*record);

    if (ktl::status::succeeded(status))
    {
        commitLsn = record->Lsn;
    }

    co_return status;
}

ktl::StatusCode TransactionManager::BeginTransaction(
    /* [in] */ Transaction & transaction,
    /* [in][optional] */ OperationData const * const metaData,
    /* [in][optional] */ OperationData const * const undo,
    /* [in][optional] */ OperationData const * const redo,
    /* [in][optional] */ OperationContext const * const operationContext) noexcept
{
    BeginTransactionOperationLogRecord::SPtr record = BeginTransactionOperationLogRecord::Create(
        transaction,
        false, // isSingleOperationTransaction
        metaData,
        undo,
        redo,
        operationContext,
        *invalidLogRecords_->Inv_PhysicalLogRecord,
        *invalidLogRecords_->Inv_TransactionLogRecord,
        GetThisAllocator());

    ktl::StatusCode status = ReplicateAndLogLogicalRecord(*record);

    RETURN_ON_FAILURE(status);

    ProcessLogicalRecordOnPrimary(*record);

    return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> TransactionManager::BeginTransactionAsync(
    /* [in] */ Transaction & transaction,
    /* [in][optional] */ OperationData const * const metaData,
    /* [in][optional] */ OperationData const * const undo,
    /* [in][optional] */ OperationData const * const redo,
    /* [in][optional] */ OperationContext const * const operationContext,
    /* [out] */ std::int64_t & commitLsn) noexcept
{
    commitLsn = Constants::InvalidLsn;

    BeginTransactionOperationLogRecord::SPtr record = BeginTransactionOperationLogRecord::Create(
        transaction,
        true, // isSingleOperationTransaction
        metaData,
        undo,
        redo,
        operationContext,
        *invalidLogRecords_->Inv_PhysicalLogRecord,
        *invalidLogRecords_->Inv_TransactionLogRecord,
        GetThisAllocator());

    ktl::StatusCode status = ReplicateAndLogLogicalRecord(*record);

    CO_RETURN_ON_FAILURE(status);

    status = co_await ProcessLogicalRecordOnPrimaryAsync(*record);

    if (ktl::status::succeeded(status))
    {
        commitLsn = record->Lsn;
    }

    co_return status;
}

Awaitable<ktl::StatusCode> TransactionManager::CommitTransactionAsync(
    /* [in] */ Transaction & transaction,
    /* [out] */ std::int64_t & commitLsn) noexcept
{
    commitLsn = Constants::InvalidLsn;

    EndTransactionLogRecord::SPtr record = nullptr;

    ktl::StatusCode status = co_await EndTransactionAsync(
        transaction, 
        true, 
        true, 
        record);
    
    CO_RETURN_ON_FAILURE(status);

    commitLsn = record->Lsn;
    co_return status;
}

ktl::StatusCode TransactionManager::InitiateLogicalRecordProcessingOnPrimary(/* [in] */ LogicalLogRecord & record) noexcept
{
    ktl::StatusCode status = checkpointManager_->ErrorIfThrottled(record);

    RETURN_ON_FAILURE(status);

    LogicalLogRecord::SPtr recordSPtr = &record;
    std::int64_t bufferedRecordsSizebytes = 0;

    switch (recordSPtr->RecordType)
    {
    case LogRecordType::Enum::BeginTransaction:
    case LogRecordType::Enum::Operation:
    case LogRecordType::Enum::EndTransaction:
        status = replicatedLogManager_->ReplicateAndLog(*recordSPtr, bufferedRecordsSizebytes, this);
        break;
    default:
        ASSERT_IFNOT(
            false,
            "{0}: InitiateLogicalRecordProcessingOnPrimary | Invalid record type {1}",
            TraceId,
            record.RecordType);
        break;
    }

    RETURN_ON_FAILURE(status);

    bool addedIndexingRecord = false;
    bool addedTruncateHeadRecord = false;

    checkpointManager_->InsertPhysicalRecordsIfNecessary(
        addedIndexingRecord,
        addedTruncateHeadRecord);

    if (recordSPtr->IsLatencySensitiveRecord || addedTruncateHeadRecord)
    {
        checkpointManager_->RequestGroupCommit();
    }
    else if (bufferedRecordsSizebytes > (transactionalReplicatorConfig_->MaxRecordSizeInKB * 1024))
    {
        Awaitable<void> flushTask = replicatedLogManager_->InnerLogManager->FlushAsync(L"InitiateLogicalRecordProcessingOnPrimary");
        ToTask(flushTask);
    }

    return status;
}

Awaitable<ktl::StatusCode> TransactionManager::EndTransactionAsync(
    /* [in] */ TransactionBase & transaction,
    /* [in] */ bool isCommitted,
    /* [in] */ bool isThisReplicaTransaction,
    /* [out] */ EndTransactionLogRecord::SPtr & result) noexcept
{
    result = EndTransactionLogRecord::Create(
        transaction,
        isCommitted,
        isThisReplicaTransaction,
        *invalidLogRecords_->Inv_PhysicalLogRecord,
        *invalidLogRecords_->Inv_TransactionLogRecord,
        GetThisAllocator());

    ktl::StatusCode status = ReplicateAndLogLogicalRecord(*result);

    CO_RETURN_ON_FAILURE(status);

    status = co_await ProcessLogicalRecordOnPrimaryAsync(*result);

    co_return status;
}

// NOTE - In managed code, this method had the replicate call while in native we do not have it here
// This is because we cannot throw out of this function if beginreplicate fails as Task's dont expect an exception to be thrown
Task TransactionManager::ProcessLogicalRecordOnPrimary(/* [in] */ TransactionLogRecord & record)
{
    KCoShared$ApiEntry();
    TransactionLogRecord::SPtr recordSPtr = &record;

    ktl::StatusCode status1 = co_await recordSPtr->AwaitApply();
    ktl::StatusCode status2 = co_await replicatedLogManager_->AwaitReplication(*recordSPtr);

    // Keeping these variables in case we need for debugging
    static_cast<void>(status1);
    static_cast<void>(status2);

    InvokeUnlockCallback(*recordSPtr);
    co_return;
}

Awaitable<ktl::StatusCode> TransactionManager::ProcessLogicalRecordOnPrimaryAsync(/* [in] */ TransactionLogRecord & record) noexcept
{
    TransactionLogRecord::SPtr recordSPtr = &record;

    ktl::StatusCode status1 = co_await recordSPtr->AwaitApply();
    ktl::StatusCode status2 = co_await replicatedLogManager_->AwaitReplication(*recordSPtr);

    ktl::StatusCode status = FIRST_NTSTATUS_ERROR(status1, status2);

    // Unlock to ensure any pending operations are released
    InvokeUnlockCallback(*recordSPtr);

    if (!ktl::status::succeeded(status))
    {
        // Use a SF_STATUS_TRANSACTION_ABORTED error code to maintain the exception contract where user can expect a specific set of errors
        co_return Data::Utilities::StatusConverter::TransactionAborted;
    }

    co_return STATUS_SUCCESS;
}

ktl::StatusCode TransactionManager::ReplicateAndLogLogicalRecord(/* [in] */ TransactionLogRecord & record) noexcept
{
    return InitiateLogicalRecordProcessingOnPrimary(record);
}

void TransactionManager::InvokeUnlockCallback(/* [in] */ TransactionLogRecord & record) noexcept
{
    operationProcessor_->Unlock(record);
}
