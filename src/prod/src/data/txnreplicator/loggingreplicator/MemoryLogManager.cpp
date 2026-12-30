// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "WriterTypes.h"
#include "MemoryLog.h"
#include "MemoryLogManager.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::Log;
using namespace Data::LoggingReplicator;
using namespace Data::LogRecordLib;

Common::StringLiteral const TraceComponent("MemoryLogManager");

MemoryLogManager::MemoryLogManager(
    /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
    /* [in] */ TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
    /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
    /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig)
    : LogManager(traceId, perfCounters, healthClient, transactionalReplicatorConfig)
    , perfCounters_(perfCounters)
    , healthClient_(healthClient)
    , transactionalReplicatorConfig_(transactionalReplicatorConfig)
{
}

MemoryLogManager::~MemoryLogManager()
{
}

MemoryLogManager::SPtr MemoryLogManager::Create(
    /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
    /* [in] */ TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
    /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
    /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
    /* [in] */ KAllocator & allocator)
{
    MemoryLogManager * pointer = _new(MEMORYLOGMANAGER_TAG, allocator) MemoryLogManager(traceId, perfCounters, healthClient, transactionalReplicatorConfig);
    THROW_ON_ALLOCATION_FAILURE(pointer);
    return MemoryLogManager::SPtr(pointer);
}

Awaitable<ktl::StatusCode> MemoryLogManager::CreateCopyLogAsync(
    /* [in] */ TxnReplicator::Epoch const startingEpoch,
    /* [in] */ std::int64_t startingLsn,
    /* [in] */ IndexingLogRecord::SPtr & newHead)
{
    IFlushCallbackProcessor::SPtr flushCallbackProcessor = physicalLogWriter_->CallbackManager->FlushCallbackProcessor;

    ktl::StatusCode status = co_await CloseCurrentLogAsync();
    CO_RETURN_ON_FAILURE(status);

    SetCurrentLogFileAliasToCopy();

    status = co_await CreateLogFileAsync(true, CancellationToken::None, logicalLog_);
    CO_RETURN_ON_FAILURE(status);

    PhysicalLogWriterCallbackManager::SPtr callbackManager = PhysicalLogWriterCallbackManager::Create(*PartitionedReplicaIdentifier, GetThisAllocator());
    callbackManager->FlushCallbackProcessor = *flushCallbackProcessor;

    physicalLogWriter_ = PhysicalLogWriter::Create(
        *PartitionedReplicaIdentifier,
        *logicalLog_,
        *callbackManager,
        LogManager::DefaultWriteCacheSizeMB * 1024 * 1024,
        false,
        *invalidLogRecords_->Inv_LogRecord,
        perfCounters_,
        healthClient_,
        transactionalReplicatorConfig_,
        GetThisAllocator());

    IndexingLogRecord::SPtr logHead = IndexingLogRecord::Create(
        startingEpoch, 
        startingLsn, 
        nullptr,
        *invalidLogRecords_->Inv_PhysicalLogRecord,
        GetThisAllocator());
    physicalLogWriter_->InsertBufferedRecord(*logHead);

    co_await physicalLogWriter_->FlushAsync(L"CreateCopyLogAsync");
    status = co_await logHead->AwaitFlush();

    CO_RETURN_ON_FAILURE(status);

    logHeadRecordPosition_ = logHead->RecordPosition;

    newHead = std::move(logHead);

    co_return status;
}

Awaitable<ktl::StatusCode> MemoryLogManager::DeleteLogAsync()
{
    if (physicalLogWriter_ != nullptr)
    {
        physicalLogWriter_->Dispose();
        physicalLogWriter_ = nullptr;
    }

    if (logicalLog_ != nullptr)
    {
        auto log = logicalLog_;
        logicalLog_ = nullptr;
        ktl::StatusCode status = co_await log->CloseAsync();
        CO_RETURN_ON_FAILURE(status);
    }

    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> MemoryLogManager::RenameCopyLogAtomicallyAsync()
{
    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> MemoryLogManager::CreateLogFileAsync(
    /* [in] */ bool createNew,
    /* [in] */ ktl::CancellationToken const & cancellationToken,
    /* [out] */ Data::Log::ILogicalLog::SPtr & result)
{
    static_cast<void>(createNew);
    static_cast<void>(cancellationToken);

    MemoryLog::SPtr memoryLogSPtr;
    ktl::StatusCode status = MemoryLog::Create(*PartitionedReplicaIdentifier, GetThisAllocator(), memoryLogSPtr);

    result = ktl::status::succeeded(status) ? static_cast<ILogicalLog *>(memoryLogSPtr.RawPtr()) : nullptr;

    co_return status;
}