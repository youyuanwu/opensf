// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "WriterTypes.h"
#include "data/logicallog/FileLogicalLog.h"
#include "data/utilities/StorageFile.h"
#include "FaultyFileLog.h"
#include "FileLogManager.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::Log;
using namespace Data::LoggingReplicator;
using namespace Data::LogRecordLib;
using namespace TxnReplicator;
using namespace Data::Utilities;

Common::StringLiteral const TraceComponent("FileLogManager");

wchar_t const * const FileLogManager::logFileNameSuffix_ = L".log";

KString::SPtr FileLogManager::GetFullPathToLog(
    KString const & folder,
    KString const & fileName,
    KAllocator & allocator)
{
    ktl::StatusCode status;
    KString::SPtr fullFileName;
#if !defined(PLATFORM_UNIX)
    status = KString::Create(fullFileName, allocator, L"\\??\\");
#else
    status = KString::Create(fullFileName, allocator, L"");
#endif
    ASSERT_IFNOT(
        ktl::status::succeeded(status),
        "Failed to create prefix with {0:x}",
        status);

    bool result = fullFileName->Concat(folder);
    ASSERT_IFNOT(
        result == true,
        "Failed to concatenate folder name");

    result = fullFileName->Concat(StorageFile::PathSeparator().c_str());
    ASSERT_IFNOT(
        result == true,
        "Failed to concatenate path separator");

    result = fullFileName->Concat(fileName);
    ASSERT_IFNOT(
        result == true,
        "Failed to concatenate filename");

    result = fullFileName->Concat(logFileNameSuffix_);
    ASSERT_IFNOT(
        result == true,
        "Failed to concatenate '.log'");

    fullFileName->SetNullTerminator();

    return fullFileName;
}

FileLogManager::FileLogManager(
    /* [in] */ PartitionedReplicaId const & traceId,
    /* [in] */ TRPerformanceCountersSPtr const & perfCounters,
    /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
    /* [in] */ TRInternalSettingsSPtr const & transactionalReplicatorConfig)
    : LogManager(traceId, perfCounters, healthClient, transactionalReplicatorConfig)
    , perfCounters_(perfCounters)
    , transactionalReplicatorConfig_(transactionalReplicatorConfig)
    , healthClient_(healthClient)
{
}

FileLogManager::~FileLogManager()
{
}

FileLogManager::SPtr FileLogManager::Create(
    /* [in] */ PartitionedReplicaId const & traceId,
    /* [in] */ TRPerformanceCountersSPtr const & perfCounters,
    /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
    /* [in] */ TRInternalSettingsSPtr const & transactionalReplicatorConfig,
    /* [in] */ KAllocator & allocator)
{
    FileLogManager * pointer = _new(FILELOGMANAGER_TAG, allocator)FileLogManager(traceId, perfCounters, healthClient, transactionalReplicatorConfig);
    THROW_ON_ALLOCATION_FAILURE(pointer);
    return FileLogManager::SPtr(pointer);
}

Awaitable<ktl::StatusCode> FileLogManager::CreateCopyLogAsync(
    /* [in] */ Epoch const startingEpoch,
    /* [in] */ std::int64_t startingLsn,
    /* [out] */ IndexingLogRecord::SPtr & newHead)
{
    IFlushCallbackProcessor::SPtr flushCallbackProcessor = physicalLogWriter_->CallbackManager->FlushCallbackProcessor;

    ktl::StatusCode status = co_await CloseCurrentLogAsync();

    CO_RETURN_ON_FAILURE(status);
    
    SetCurrentLogFileAliasToCopy();

    KString::SPtr fullPathToLog = GetFullPathToLog(*logFileDirectoryPath_, *currentLogFileAlias_, GetThisAllocator());
    Common::ErrorCode ec = StorageFile::Delete(fullPathToLog->operator wchar_t const *());

    if (!ec.IsSuccess())
    {
        EventSource::Events->FileLogManagerDeleteLogFailed(
            TracePartitionId,
            ReplicaId,
            ec,
            ToStringLiteral(*currentLogFileAlias_));
    }

    status = co_await CreateLogFileAsync(false, CancellationToken::None, logicalLog_);

    PhysicalLogWriterCallbackManager::SPtr callbackManager = PhysicalLogWriterCallbackManager::Create(
        *PartitionedReplicaIdentifier,
        GetThisAllocator());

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

Awaitable<ktl::StatusCode> FileLogManager::DeleteLogAsync()
{
    ktl::StatusCode status = STATUS_SUCCESS;

    if (physicalLogWriter_ != nullptr)
    {
        physicalLogWriter_->Dispose();
    }

    if (logicalLog_ != nullptr)
    {
        status = co_await CloseLogAsync();

        CO_RETURN_ON_FAILURE(status);
    }

    KString::SPtr backupFileAlias = LogManager::Concat(
        *baseLogFileAlias_,
        BackupSuffix,
        GetThisAllocator());

    EventSource::Events->FileLogManagerDeleteFile(
        TracePartitionId,
        ReplicaId,
        ToStringLiteral(*backupFileAlias));

    DeleteLogFileAsync(*backupFileAlias);

    KString::SPtr copyFileAlias = LogManager::Concat(
        *baseLogFileAlias_,
        CopySuffix,
        GetThisAllocator());

    EventSource::Events->FileLogManagerDeleteFile(
        TracePartitionId,
        ReplicaId,
        ToStringLiteral(*copyFileAlias));

    DeleteLogFileAsync(*copyFileAlias);

    EventSource::Events->FileLogManagerDeleteFile(
       TracePartitionId,
        ReplicaId,
        ToStringLiteral(*baseLogFileAlias_));

    DeleteLogFileAsync(*baseLogFileAlias_);

    co_return status;
}

void FileLogManager::DeleteLogFileAsync(KString const & fileName)
{
    KString::SPtr fullPath = GetFullPathToLog(
        *logFileDirectoryPath_, 
        fileName, 
        GetThisAllocator());
        
    if (StorageFile::Exists(fullPath->operator wchar_t const *()))
    {
        Common::ErrorCode ec = StorageFile::Delete(fullPath->operator wchar_t const *());

        if (!ec.IsSuccess())
        {
            EventSource::Events->FileLogManagerDeleteFileFailed(
                TracePartitionId,
                ReplicaId,
                ToStringLiteral(fileName),
                ec);
        }
    }
}

Awaitable<ktl::StatusCode> FileLogManager::CreateLogFileAsync(
    /* [in] */ bool createNew,
    /* [in] */ CancellationToken const & cancellationToken,
    /* [out] */ ILogicalLog::SPtr & result)
{
    static_cast<void>(createNew);
    static_cast<void>(cancellationToken);

    KString::SPtr fullLogFileName = GetFullPathToLog(
        *logFileDirectoryPath_,
        *currentLogFileAlias_,
        GetThisAllocator());
    
    if (!StorageFile::Exists(fullLogFileName->operator wchar_t const *()))
    {
        // If the current log does not exist, use the backup file if it exists
        KString::SPtr backupFileAlias = LogManager::Concat(
            *baseLogFileAlias_,
            BackupSuffix,
            GetThisAllocator());

        KString::SPtr backupFullLogFileName = GetFullPathToLog(
            *logFileDirectoryPath_,
            *backupFileAlias,
            GetThisAllocator());

        if (StorageFile::Exists(backupFullLogFileName->operator wchar_t const *()))
        {
            // If the backup file exists, rename it to the current log file name.
            StorageFile::Move(backupFullLogFileName->operator wchar_t const *(), fullLogFileName->operator wchar_t const *());
        }
    }
    
    FaultyFileLog::SPtr fileLog = nullptr;
    ktl::StatusCode status = FaultyFileLog::Create(
        *PartitionedReplicaIdentifier,
        GetThisAllocator(), 
        fileLog);

    CO_RETURN_ON_FAILURE(status);
    
    KWString fileName(GetThisAllocator(), *fullLogFileName);
    status = co_await fileLog->OpenAsync(fileName);

    CO_RETURN_ON_FAILURE(status);
    
    result = fileLog.RawPtr();
    co_return status;
}

Awaitable<ktl::StatusCode> FileLogManager::RenameCopyLogAtomicallyAsync()
{
    ASSERT_IFNOT(
        IsCompletelyFlushed == true,
        "{0}: replicatedLogManager.LogManager.IsCompleteFlushed should be true when renaming copy log atomically",
        TraceId);

    LogRecord::SPtr tailRecord = physicalLogWriter_->CurrentLogTailRecord;
    PhysicalLogWriterCallbackManager::SPtr callBackManager = physicalLogWriter_->CallbackManager;
    physicalLogWriter_->ResetCallbackManager = true;
    ktl::StatusCode closedError = physicalLogWriter_->ClosedError;
    ktl::StatusCode status = STATUS_SUCCESS;

    status = co_await CloseCurrentLogAsync();

    if (!ktl::status::succeeded(status))
    {
        EventSource::Events->FileLogManagerRenameCopyLogAtomicallyException(
            TracePartitionId,
            ReplicaId,
            status,
            "");

        callBackManager->Dispose();
        co_return status;
    }

    KString::SPtr fullCurrentLogFileName = GetFullPathToLog(
        *logFileDirectoryPath_,
        *currentLogFileAlias_,
        GetThisAllocator());

    KString::SPtr fullBaseLogFileName = GetFullPathToLog(
        *logFileDirectoryPath_,
        *baseLogFileAlias_,
        GetThisAllocator());

    KString::SPtr backupFileAlias = LogManager::Concat(
        *baseLogFileAlias_,
        BackupSuffix,
        GetThisAllocator());

    KString::SPtr fullBackupLogFileName = GetFullPathToLog(
        *logFileDirectoryPath_,
        *backupFileAlias,
        GetThisAllocator());
    
    Common::ErrorCode ec = StorageFile::Replace(
        fullCurrentLogFileName->operator wchar_t const *(),
        fullBaseLogFileName->operator wchar_t const *(),
        fullBackupLogFileName->operator wchar_t const *(),
        false);

    if (!ec.IsSuccess())
    {
        EventSource::Events->FileLogManagerRenameCopyLogAtomicallyException(
            TracePartitionId,
            ReplicaId,
            STATUS_ABANDONED,
            "");

        callBackManager->Dispose();
        co_return STATUS_ABANDONED;
    }

    currentLogFileAlias_ = baseLogFileAlias_;

    status = co_await CreateLogFileAsync(false, CancellationToken::None, logicalLog_);

    if (!ktl::status::succeeded(status))
    {
        EventSource::Events->FileLogManagerRenameCopyLogAtomicallyException(
            TracePartitionId,
            ReplicaId,
            status,
            "");

        callBackManager->Dispose();
        co_return status;
    }

    // write cursor is auto-position to eos

    physicalLogWriter_ = PhysicalLogWriter::Create(
        *PartitionedReplicaIdentifier,
        *logicalLog_,
        *callBackManager,
        LogManager::DefaultWriteCacheSizeMB * 1024 * 1024,
        false,
        *tailRecord,
        perfCounters_,
        healthClient_,
        transactionalReplicatorConfig_,
        closedError,
        GetThisAllocator());

    EventSource::Events->FileLogManagerRenameCopyLogAtomically(
        TracePartitionId,
        ReplicaId,
        logHeadRecordPosition_,
        tailRecord->RecordType,
        tailRecord->Lsn,
        tailRecord->Psn,
        tailRecord->RecordPosition);

    ASSERT_IFNOT(
        IsCompletelyFlushed == true,
        "{0}: replicatedLogManager.LogManager.IsCompleteFlushed should be true when renaming copy log atomically",
        TraceId);

    co_return status;
}
