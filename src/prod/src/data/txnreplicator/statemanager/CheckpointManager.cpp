// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DispatchTypes.h"
#include "CheckpointTypes.h"
#include "CheckpointManager.h"
#include "data/utilities/StorageFile.h"

import std;
import opensf.data.paths;
import opensf.common.tracing;

using std::wstring;

using namespace ktl;
using namespace Data;
using namespace Data::Utilities;
using namespace Data::StateManager;

ktl::StatusCode CheckpointManager::Create(
    /* [in] */ Data::Utilities::PartitionedReplicaId const & traceType,
    /* [in] */ ApiDispatcher & apiDispatcher,
    /* [in] */ KStringView const & workFolderPath,
    /* [in] */ KStringView const & replicaFolderPath,
    /* [in] */ SerializationMode::Enum serializationMode,
    /* [in] */ KAllocator & allocator,
    /* [out] */ SPtr & result) noexcept
{
    result = _new(CHECKPOINT_MANAGER_TAG, allocator) CheckpointManager(traceType, apiDispatcher, workFolderPath, replicaFolderPath, serializationMode);

    if (result == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    if (!ktl::status::succeeded(result->Status()))
    {
        return (SPtr(std::move(result)))->Status();
    }

    return STATUS_SUCCESS;
}

void CheckpointManager::PrepareCheckpoint(
    /* [in] */ MetadataManager const & metadataManager,
    /* [in] */ FABRIC_SEQUENCE_NUMBER checkpointLSN)
{
    ktl::StatusCode status = STATUS_UNSUCCESSFUL;

    // Add active state providers to the list of state providers to checkpoint.
    std::vector<Metadata::CSPtr> activeStateProviders;
    status = metadataManager.GetInMemoryMetadataArray(
        StateProviderFilterMode::Active,
        activeStateProviders);
    Helper::ThrowIfNecessary(
        status,
        TracePartitionId,
        ReplicaId,
        L"PrepareCheckpoint: GetInMemoryMetadataArray.",
        Helper::CheckpointManager);

    // Clean up snapshot and reserve the size of active state providers.
    prepareCheckpointActiveMetadataSnapshot_.clear();
    prepareCheckpointActiveMetadataSnapshot_.reserve(activeStateProviders.size());

    for (auto const& current : activeStateProviders)
    {
        Metadata::CSPtr copiedMetadata;
        status = Metadata::Create(
            *current->Name,
            *current->TypeString,
            *current->StateProvider,
            current->InitializationParameters.RawPtr(),
            current->StateProviderId,
            current->ParentId,
            current->CreateLSN,
            current->DeleteLSN,
            MetadataMode::Active,
            false,
            GetThisAllocator(),
            copiedMetadata);
        Helper::ThrowIfNecessary(
            status,
            TracePartitionId,
            ReplicaId,
            L"PrepareCheckpoint: Metadata::Create",
            Helper::CheckpointManager);

        auto result = prepareCheckpointActiveMetadataSnapshot_.insert(
            std::pair<std::int64_t, Metadata::CSPtr>(
                copiedMetadata->StateProviderId, 
                copiedMetadata));
        ASSERT_IFNOT(
            result.second == true,
            "{0}: PrepareCheckpoint: Active StateProvider add to the PrepareCheckpointSnapshot failed, CheckpointLSN: {1}, SPId: {2}",
            TraceId,
            checkpointLSN,
            current->StateProviderId);
    }

    // Add soft deleted state providers to the list of state providers to checkpoint.
    // PrepareCheckpoint has to snap deleted state providers because copy uses this snap and copy needs to know
    // deletes stated providers to be able to handle duplicates that can be applied on copy.
    std::vector<Metadata::CSPtr> deletedStateProviders;
    status = metadataManager.GetDeletedConstMetadataArray(deletedStateProviders);
    Helper::ThrowIfNecessary(
        status,
        TracePartitionId,
        ReplicaId,
        L"PrepareCheckpoint: GetDeletedConstMetadataArray.",
        Helper::CheckpointManager);

    // Clean up snapshot and reserve the size of deleted state providers.
    prepareCheckpointDeletedMetadataSnapshot_.clear();
    prepareCheckpointDeletedMetadataSnapshot_.reserve(deletedStateProviders.size());

    for (auto const& current : deletedStateProviders)
    {
        if (current->MetadataMode != MetadataMode::DelayDelete)
        {
            continue;
        }

        Metadata::CSPtr copiedMetadata;
        status = Metadata::Create(
            *current->Name,
            *current->TypeString,
            *current->StateProvider,
            current->InitializationParameters.RawPtr(),
            current->StateProviderId,
            current->ParentId,
            current->CreateLSN,
            current->DeleteLSN,
            current->MetadataMode,
            false,
            GetThisAllocator(),
            copiedMetadata);
        Helper::ThrowIfNecessary(
            status,
            TracePartitionId,
            ReplicaId,
            L"PrepareCheckpoint: Metadata::Create",
            Helper::CheckpointManager);

        auto result = prepareCheckpointDeletedMetadataSnapshot_.insert(
            std::pair<std::int64_t, Metadata::CSPtr>(
                copiedMetadata->StateProviderId, 
                copiedMetadata));
        ASSERT_IFNOT(
            result.second == true,
            "{0}: PrepareCheckpoint: Deleted StateProvider add to the PrepareCheckpointSnapshot failed, CheckpointLSN: {1}, SPId: {2}",
            TraceId,
            checkpointLSN,
            current->StateProviderId);
    }

    prepareCheckpointLSN_ = checkpointLSN;
}

Awaitable<void> CheckpointManager::PerformCheckpointAsync(
    /* [in] */ MetadataManager const & metadataManager,
    /* [in] */ CancellationToken const & cancellationToken,
    /* [in] */ bool hasPersistedState)
{
    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_UNSUCCESSFUL;

    std::vector<SerializableMetadata::CSPtr> serializableMetadataCollection;

    try
    {
        std::lock_guard guard(checkpointStateLock_);

        auto const count = prepareCheckpointActiveMetadataSnapshot_.size() + prepareCheckpointDeletedMetadataSnapshot_.size();
        serializableMetadataCollection.reserve(count);
        copyOrCheckpointMetadataSnapshot_.clear();
        copyOrCheckpointMetadataSnapshot_.reserve(count);

        this->PopulateSnapshotAndMetadataCollection(serializableMetadataCollection, MetadataMode::Active);
        this->PopulateSnapshotAndMetadataCollection(serializableMetadataCollection, MetadataMode::DelayDelete);
    }
    catch (std::bad_alloc const&) { throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES); }

    if (hasPersistedState == false)
    {
        // No need to write to disk
        // TODO: RDBug 13398799: Trace PerformCheckpoint in volatile case
        co_return;
    }

    // In the checkpoint file write path, we need to pass in the PrepareCheckpointLSN and write in the file.
    KWString filePath = KWString(GetThisAllocator(), tempCheckpointFilePath_->ToUNICODE_STRING());
    CheckpointFile::SPtr checkpointFileSPtr = nullptr;
    status = CheckpointFile::Create(
        *(this->PartitionedReplicaIdentifier),
        filePath,
        GetThisAllocator(),
        checkpointFileSPtr);
    Helper::ThrowIfNecessary(
        status,
        TracePartitionId,
        ReplicaId,
        L"PerformCheckpointAsync: Create CheckpointFile.",
        Helper::CheckpointManager);
    
    co_await checkpointFileSPtr->WriteAsync(
        serializableMetadataCollection,
        serializationMode_,
        false,
        prepareCheckpointLSN_,
        cancellationToken);

    StateManagerEventSource::Events->CheckpointManagerPerformCheckpoint(
        TracePartitionId,
        ReplicaId,
        serializableMetadataCollection.size(),
        checkpointFileSPtr->FileSize);

    co_return;
}

Awaitable<void> CheckpointManager::CompleteCheckpointAsync(
    /* [in] */ MetadataManager const & metadataManager,
    /* [in] */ CancellationToken const & cancellationToken)
{
    KShared$ApiEntry();

    StateManagerEventSource::Events->CheckpointManagerCompleteCheckpointStart(
        TracePartitionId,
        ReplicaId);

    if (StorageFile::Exists(static_cast<wchar_t const *>(*tempCheckpointFilePath_)))
    {
        co_await CheckpointFile::SafeFileReplaceAsync(
            *PartitionedReplicaIdentifier,
            *currentCheckpointFilePath_,
            *tempCheckpointFilePath_,
            *backupCheckpointFilePath_,
            cancellationToken,
            GetThisAllocator());
    }
    else if (StorageFile::Exists(static_cast<wchar_t const *>(*backupCheckpointFilePath_)))
    {
        bool currentCheckpointExists = StorageFile::Exists(static_cast<wchar_t const *>(*currentCheckpointFilePath_));

        ASSERT_IFNOT(
            currentCheckpointExists, 
            "{0}: Checkpoint file: {1} does not exist during complete checkpoint",
            TraceId,
            static_cast<wchar_t const *>(*currentCheckpointFilePath_));

        Common::ErrorCode errorCode = StorageFile::Delete(static_cast<wchar_t const *>(*backupCheckpointFilePath_));
        if (!errorCode.IsSuccess())
        {
            Helper::ThrowIfNecessary(
                errorCode,
                TracePartitionId,
                ReplicaId,
                L"CompleteCheckpointAsync: Delete BackupCheckpointFile.",
                Helper::CheckpointManager);
            throw Exception(StatusConverter::Convert(errorCode.ToHResult()));
        }
    }
    else
    {
        StateManagerEventSource::Events->CheckpointManagerCompleteCheckpointNotRename(
            TracePartitionId,
            ReplicaId);
    }

    StateManagerEventSource::Events->CheckpointManagerCompleteCheckpointFinished(
        TracePartitionId,
        ReplicaId);

    co_return;
}

Awaitable<void> CheckpointManager::RecoverCheckpointAsync(
    /* [in] */ MetadataManager & metadataManager,
    /* [out] */ RecoveredMetadata & recoveredMetadata,
    /* [in] */ CancellationToken const & cancellationToken)
{
    KShared$ApiEntry();

    ASSERT_IFNOT(metadataManager.IsEmpty() == true, "{0}: In memory state is empty during recover checkpoint", TraceId);

    if (!StorageFile::Exists(static_cast<wchar_t const *>(*currentCheckpointFilePath_)))
    {
        // Write the first (empty) checkpoint file, adding FABRIC_AUTO_SEQUENCE_NUMBER(0) to the PrepareCheckpointLSN.
        // In this way, we can assert with PrepareCheckpointLSN, it must be larger than FABRIC_INVALID_SEQUENCE_NUMBER(-1).
        prepareCheckpointLSN_ = FABRIC_AUTO_SEQUENCE_NUMBER;
        co_await PerformCheckpointAsync(metadataManager, cancellationToken);
        co_await CompleteCheckpointAsync(metadataManager, cancellationToken);
        recoveredMetadata.reset();
        co_return;
    }

    StateManagerEventSource::Events->CheckpointManagerRecover(
        TracePartitionId,
        ReplicaId,
        Utilities::ToStringLiteral(*currentCheckpointFilePath_));

    KWString filePath = KWString(GetThisAllocator(), currentCheckpointFilePath_->ToUNICODE_STRING());

    // Although we pass in the prepareCheckpointLSN, the checkpoint file is making sure it will not be used
    // since it's a reading path.
    CheckpointFile::SPtr checkpointFileSPtr = nullptr;
    ktl::StatusCode status = CheckpointFile::Create(
        *(this->PartitionedReplicaIdentifier),
        filePath,
        GetThisAllocator(),
        checkpointFileSPtr);
    Helper::ThrowIfNecessary(
        status,
        TracePartitionId,
        ReplicaId,
        L"RecoverCheckpointAsync: Create CheckpointFileSPtr.",
        Helper::CheckpointManager);
    
    co_await checkpointFileSPtr->ReadAsync(cancellationToken);
    prepareCheckpointLSN_ = checkpointFileSPtr->PropertiesSPtr->PrepareCheckpointLSN;

    std::vector<Metadata::SPtr> recoveredMetadataList;

    std::uint32_t count = 0;
    std::uint32_t activeCount = 0;
    std::uint32_t deleteCount = 0;

    CheckpointFileAsyncEnumerator::SPtr enumerator = checkpointFileSPtr->GetAsyncEnumerator();

    while (true)
    {
        SerializableMetadata::CSPtr serializableMetadata = nullptr;
        status = co_await enumerator->GetNextAsync(cancellationToken, serializableMetadata);
        if (status == STATUS_NOT_FOUND)
        {
            // No more item in the Enumerator.
            break;
        }
        
        if (ktl::status::succeeded(status) == false)
        {
            co_await enumerator->CloseAsync();

            Helper::ThrowIfNecessary(
                status,
                TracePartitionId,
                ReplicaId,
                L"RecoverCheckpointAsync: CheckpointFileAsyncEnumerator GetNextAsync failed.",
                Helper::CheckpointManager);
        }

        ++count;
        TxnReplicator::IStateProvider2::SPtr stateProvider;
        status = apiDispatcherSPtr_->CreateStateProvider(
            *serializableMetadata->Name,
            serializableMetadata->StateProviderId,
            *serializableMetadata->TypeString,
            serializableMetadata->InitializationParameters.RawPtr(),
            stateProvider);
        if (ktl::status::succeeded(status) == false)
        {
            co_await enumerator->CloseAsync();

            Helper::ThrowIfNecessary(
                status,
                TracePartitionId,
                ReplicaId,
                L"RecoverCheckpointAsync: CreateStateProvider throw exception.",
                Helper::CheckpointManager);
        }

        Metadata::SPtr metadataSPtr = nullptr;
        status = Metadata::Create(
            *serializableMetadata->Name,
            *serializableMetadata->TypeString,
            *stateProvider,
            serializableMetadata->InitializationParameters.RawPtr(),
            serializableMetadata->StateProviderId,
            serializableMetadata->ParentStateProviderId,
            serializableMetadata->CreateLSN,
            serializableMetadata->DeleteLSN,
            serializableMetadata->MetadataMode,
            false,
            GetThisAllocator(),
            metadataSPtr);
        co_await CloseEnumeratorAndThrowIfOnFailureAsync(status, *enumerator);

        try { recoveredMetadataList.push_back(metadataSPtr); }
        catch (std::bad_alloc const&) { status = STATUS_INSUFFICIENT_RESOURCES; }
        co_await CloseEnumeratorAndThrowIfOnFailureAsync(status, *enumerator);

        if (metadataSPtr->MetadataMode == MetadataMode::Active)
        {
            co_await metadataManager.AcquireLockAndAddAsync(
                *metadataSPtr->Name,
                *metadataSPtr,
                Common::TimeSpan::MaxValue, 
                cancellationToken);

            ++activeCount;
        }
        else
        {
            if (metadataSPtr->MetadataMode != MetadataMode::DelayDelete && metadataSPtr->MetadataMode != MetadataMode::FalseProgress)
            {
                co_await enumerator->CloseAsync();
                Helper::ThrowIfNecessary(
                    Data::Utilities::StatusConverter::InvalidOperation,
                    TracePartitionId,
                    ReplicaId,
                    L"RecoverCheckpointAsync: Invalid metadata mode.",
                    Helper::CheckpointManager);

                throw Exception(Data::Utilities::StatusConverter::InvalidOperation); // "StateManager.LocalStateRecoverCheckpointAsync. Invalid metadata mode {0}"
            }

            bool isAdded = metadataManager.AddDeleted(metadataSPtr->StateProviderId, *metadataSPtr);
            ASSERT_IFNOT(isAdded, "{0}: Failed to add state provider: {1} to the delete list", TraceId, metadataSPtr->StateProviderId);

            ++deleteCount;
        }
    }

    co_await enumerator->CloseAsync();

    StateManagerEventSource::Events->CheckpointManagerRecoverSummary(
        TracePartitionId,
        ReplicaId,
        count,
        activeCount,
        deleteCount);

    {
        std::lock_guard guard(checkpointStateLock_);

        std::vector<Metadata::CSPtr> activeStateProviders;
        status = metadataManager.GetInMemoryMetadataArray(
            StateProviderFilterMode::FilterMode::Active,
            activeStateProviders);
        Helper::ThrowIfNecessary(
            status,
            TracePartitionId,
            ReplicaId,
            L"RecoverCheckpointAsync: GetInMemoryMetadataArray.",
            Helper::CheckpointManager);

        for (auto const& current : activeStateProviders)
        {
            Metadata::CSPtr copiedMetadata;
            status = Metadata::Create(
                *current->Name,
                *current->TypeString,
                *current->StateProvider,
                current->InitializationParameters.RawPtr(),
                current->StateProviderId,
                current->ParentId,
                current->CreateLSN,
                current->DeleteLSN,
                current->MetadataMode,
                false,
                GetThisAllocator(),
                copiedMetadata);
            Helper::ThrowIfNecessary(
                status,
                TracePartitionId,
                ReplicaId,
                L"RecoverCheckpointAsync: Create active Metadata.",
                Helper::CheckpointManager);

            auto result = copyOrCheckpointMetadataSnapshot_.insert(
                std::pair<std::int64_t, Metadata::CSPtr>(
                    copiedMetadata->StateProviderId, 
                    copiedMetadata));
            ASSERT_IFNOT(
                result.second == true,
                "{0}: RecoverCheckpointAsync: Add Active StateProvider to the CopyOrCheckpointSnapshot failed, SPId: {1}",
                TraceId,
                current->StateProviderId);
        }

        std::vector<Metadata::CSPtr> softDeletedStateProviders;
        status = metadataManager.GetDeletedConstMetadataArray(softDeletedStateProviders);
        Helper::ThrowIfNecessary(
            status,
            TracePartitionId,
            ReplicaId,
            L"RecoverCheckpointAsync: GetDeletedConstMetadataArray.",
            Helper::CheckpointManager);

        for (auto const& current : softDeletedStateProviders)
        {
            ASSERT_IFNOT(current->MetadataMode != MetadataMode::Active, "{0}: Metadata mode: {1} is not Active", TraceId, current->MetadataMode);

            Metadata::CSPtr copiedMetadata;
            status = Metadata::Create(
                *current->Name,
                *current->TypeString,
                *current->StateProvider,
                current->InitializationParameters.RawPtr(),
                current->StateProviderId,
                current->ParentId,
                current->CreateLSN,
                current->DeleteLSN,
                current->MetadataMode,
                false,
                GetThisAllocator(),
                copiedMetadata);
            Helper::ThrowIfNecessary(
                status,
                TracePartitionId,
                ReplicaId,
                L"RecoverCheckpointAsync: Create softDeleted Metadata.",
                Helper::CheckpointManager);

            auto result = copyOrCheckpointMetadataSnapshot_.insert(
                std::pair<std::int64_t, Metadata::CSPtr>(
                    copiedMetadata->StateProviderId, 
                    copiedMetadata));
            ASSERT_IFNOT(
                result.second == true,
                "{0}: RecoverCheckpointAsync: Add Deleted StateProvider to the CopyOrCheckpointSnapshot failed, SPId: {1}",
                TraceId,
                current->StateProviderId);
        }
    }

    recoveredMetadata = std::move(recoveredMetadataList);
}

TxnReplicator::OperationDataStream::SPtr CheckpointManager::GetCurrentState(
    /* [in] */ FABRIC_REPLICA_ID targetReplicaId)
{
    ktl::StatusCode status = STATUS_UNSUCCESSFUL;
    Common::Stopwatch stopwatch;

    stopwatch.Start();
    std::shared_lock guard(checkpointStateLock_);

    NamedOperationDataStream::SPtr namedOperationDataStream;
    status = NamedOperationDataStream::Create(
        *PartitionedReplicaIdentifier, 
        serializationMode_,
        GetThisAllocator(), 
        namedOperationDataStream);
    Helper::ThrowIfNecessary(
        status,
        TracePartitionId,
        ReplicaId,
        L"GetCurrentState: Create NamedOperationDataStream.",
        Helper::CheckpointManager);

    std::int64_t time = stopwatch.ElapsedMilliseconds;
    auto sortedMetadata = GetOrderedMetadataArray();
    time = stopwatch.ElapsedMilliseconds - time;
    
    std::vector<SerializableMetadata::CSPtr> checkpointMetadataArray;
    try { checkpointMetadataArray.reserve(sortedMetadata.size()); }
    catch (std::bad_alloc const&) { throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES); }

    for (auto const& metadata : sortedMetadata)
    {
        SerializableMetadata::CSPtr serializableMetadata;
        status = SerializableMetadata::Create(*metadata, GetThisAllocator(), serializableMetadata);
        Helper::ThrowIfNecessary(
            status,
            TracePartitionId,
            ReplicaId,
            L"GetCurrentState: Create SerializableMetadata.",
            Helper::CheckpointManager);

        // Insert in descending sorted order for hierarchy.
        checkpointMetadataArray.push_back(std::move(serializableMetadata));
    }

    // #9175765: Ktl should support creating with KUriView const
    KUri::CSPtr stateManagerName;
    status = KUri::Create(Constants::StateManagerName.Get(KUriView::eRaw), GetThisAllocator(), stateManagerName);
    Helper::ThrowIfNecessary(
        status,
        TracePartitionId,
        ReplicaId,
        L"GetCurrentState: Create stateManagerName.",
        Helper::CheckpointManager);

    StateProviderIdentifier stateManagerIdentifier(*stateManagerName, Constants::StateManagerId);

    CopyOperationDataStream::SPtr copyOperationDataStream;
    status = CopyOperationDataStream::Create(*PartitionedReplicaIdentifier, checkpointMetadataArray, targetReplicaId, serializationMode_, GetThisAllocator(),copyOperationDataStream);
    Helper::ThrowIfNecessary(
        status,
        TracePartitionId,
        ReplicaId,
        L"GetCurrentState: Create CopyOperationDataStream.",
        Helper::CheckpointManager);
    
    namedOperationDataStream->Add(stateManagerIdentifier, *copyOperationDataStream);

    for (auto const& metadata : sortedMetadata)
    {
        if (metadata->MetadataMode != MetadataMode::Active)
        {
            continue;
        }

        // A state provider can have a empty state, in which case, the operationDataStream will be nullptr
        TxnReplicator::OperationDataStream::SPtr operationDataStream = metadata->StateProvider->GetCurrentState();

        // If the state provider operationDataStream is nullptr, just skip this state provider
        if (operationDataStream == nullptr)
        {
            StateManagerEventSource::Events->CheckpointManagerNullState(
                TracePartitionId,
                ReplicaId,
                metadata->StateProviderId);
            continue;
        }

        StateProviderIdentifier stateProviderIdentifier(*metadata->Name, metadata->StateProviderId);
        namedOperationDataStream->Add(stateProviderIdentifier, *operationDataStream);

        StateManagerEventSource::Events->CheckpointManagerNotNullState(
            TracePartitionId,
            ReplicaId,
            metadata->StateProviderId);
    }

    stopwatch.Stop();

    StateManagerEventSource::Events->CheckpointManagerGetStateSummary(
        TracePartitionId,
        ReplicaId,
        stopwatch.ElapsedMilliseconds,
        time);

    return namedOperationDataStream.RawPtr();
}

void CheckpointManager::RemoveStateProvider(
    /* [in] */ std::int64_t stateProviderId)
{
    {
        std::lock_guard guard(checkpointStateLock_);

        // Both item exist and non-exist case, the undered_map erase will successfully return,
        // so we don't need to check status and return as before.
        size_t count = copyOrCheckpointMetadataSnapshot_.erase(stateProviderId);
        ASSERT_IFNOT(count == 0 || count == 1, 
            "{0}:RemoveStateProvider: There should be only one state provider with the specific key, SPId: {1}",
            TraceId,
            stateProviderId);
    }
}

// Backup the state manager's checkpoint
// Algorithms:
//   1.Delete the file if exists
//   2.Get the metadatas in CopyOrCheckpointMetadataSnapshot
//   3.Write the checkpoint file
ktl::Awaitable<void> CheckpointManager::BackupCheckpointAsync(
    /* [in] */ KString const & backupDirectory,
    /* [in] */ CancellationToken const & cancellationToken)
{
    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_UNSUCCESSFUL;
    KString::SPtr backupFilePath = KPath::Combine(backupDirectory, L"backup.chkpt", GetThisAllocator());

    // Assert if the backup file already exists, because backup manager ensure the folder is empty.
    bool isExist = StorageFile::Exists(static_cast<wchar_t const *>(*backupFilePath));
    ASSERT_IFNOT(isExist == false, "{0}: The backup folder should be empty.", TraceId);

    std::vector<SerializableMetadata::CSPtr> serializableMetadataCollection;

    try
    {
        std::shared_lock guard(checkpointStateLock_);
        serializableMetadataCollection.reserve(copyOrCheckpointMetadataSnapshot_.size());

        // CopyOrCheckpointMetadataSnapshot gets updated only during perform checkpoint and replicator guarantees that perform 
        // and backup cannot happen at the same time, so it is safe to use it here.
        for (auto const& [id, metadataCSPtr] : copyOrCheckpointMetadataSnapshot_)
        {
            ASSERT_IFNOT(metadataCSPtr != nullptr, "{0}: Null metadata on apply", TraceId);
            SerializableMetadata::CSPtr serializableMetadataCSPtr = nullptr;
            status = SerializableMetadata::Create(*metadataCSPtr, GetThisAllocator(), serializableMetadataCSPtr);
            Helper::ThrowIfNecessary(
                status,
                TracePartitionId,
                ReplicaId,
                L"BackupCheckpointAsync: Create SerializableMetadata.",
                Helper::CheckpointManager);

            serializableMetadataCollection.push_back(std::move(serializableMetadataCSPtr));
        }
    }
    catch (std::bad_alloc const&) { throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES); }

    KWString backupCheckpointFileName(GetThisAllocator(), *backupFilePath);
    CheckpointFile::SPtr checkpointFileSPtr = nullptr;

    status= CheckpointFile::Create(
        *(this->PartitionedReplicaIdentifier), 
        backupCheckpointFileName, 
        GetThisAllocator(),
        checkpointFileSPtr);
    Helper::ThrowIfNecessary(
        status,
        TracePartitionId,
        ReplicaId,
        L"BackupCheckpointAsync: CheckpointFile::Create.",
        Helper::CheckpointManager);

    // #12249219: Without the "allowPrepareCheckpointLSNToBeInvalid" being set to true in the backup code path, 
    // It is possible for all backups before the first checkpoint after the upgrade to fail.
    co_await checkpointFileSPtr->WriteAsync(
        serializableMetadataCollection,
        serializationMode_,
        true,
        prepareCheckpointLSN_,
        cancellationToken);

    co_return;
}

// Restore process
// Algorithms:
//   1.Validate the backup file is not corrupt.
//   2.Replace the file
ktl::Awaitable<void> CheckpointManager::RestoreCheckpointAsync(
    /* [in] */ KString const & backupDirectory,
    /* [in] */ CancellationToken const & cancellationToken)
{
    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_UNSUCCESSFUL;

    StateManagerEventSource::Events->CheckpointManagerRestoreCheckpointStart(
        TracePartitionId,
        ReplicaId);

    // Validate the backup.
    KString::SPtr backupFilePath = KPath::Combine(backupDirectory, L"backup.chkpt", GetThisAllocator());

    if (!StorageFile::Exists(static_cast<wchar_t const *>(*backupFilePath)))
    {
        Helper::ThrowIfNecessary(
            STATUS_INTERNAL_DB_CORRUPTION,
            TracePartitionId,
            ReplicaId,
            L"RestoreCheckpointAsync: BackupFile does not exist.",
            Helper::CheckpointManager);
    }

    KWString backupCheckpointFileName(GetThisAllocator(), *backupFilePath);
    Helper::ThrowIfNecessary(
        backupCheckpointFileName.Status(),
        TracePartitionId,
        ReplicaId,
        L"RestoreCheckpointAsync: Allocation of backup file name failed.",
        Helper::CheckpointManager);

    // Although we pass in the prepareCheckpointLSN, the checkpoint file is making sure it will not be used
    // since it's a reading path.
    CheckpointFile::SPtr checkpointFileSPtr = nullptr;
    status = CheckpointFile::Create(
        *(this->PartitionedReplicaIdentifier),
        backupCheckpointFileName,
        GetThisAllocator(),
        checkpointFileSPtr);
    Helper::ThrowIfNecessary(
        status,
        TracePartitionId,
        ReplicaId,
        L"RestoreCheckpointAsync: CheckpointFile::Create",
        Helper::CheckpointManager);

    try
    {
        // Validate the backup file is not corrupt.
        co_await checkpointFileSPtr->ReadAsync(cancellationToken);
    }
    catch (Exception & exception)
    {
        StateManagerEventSource::Events->CheckpointManagerError(
            TracePartitionId,
            ReplicaId,
            L"RestoreCheckpointAsync: CheckpointFile::ReadAsync",
            exception.GetStatus());
        throw;
    }

    // Set PrepareCheckpointLSN to the value reading from the file.
    prepareCheckpointLSN_ = checkpointFileSPtr->PropertiesSPtr->PrepareCheckpointLSN;

    // Consistency checks.
    ASSERT_IFNOT(StorageFile::Exists(static_cast<wchar_t const *>(*currentCheckpointFilePath_)) == false, "{0}: RestoreCheckpointAsync: Checkpoint file must not exist.", TraceId);
    ASSERT_IFNOT(StorageFile::Exists(static_cast<wchar_t const *>(*tempCheckpointFilePath_)) == false, "{0}: RestoreCheckpointAsync: Temporary checkpoint file must not exist.", TraceId);

    // Now that it's safely copied, we can atomically move it to be the current checkpoint.
    // Note: Set Common::File::Move throwIfFail to false to invoke returning error code, otherwise it will throw system_error.
    Common::ErrorCode errorCode = StorageFile::Move(
        static_cast<wchar_t const *>(*backupFilePath),
        static_cast<wchar_t const *>(*currentCheckpointFilePath_),
        false);

    if (errorCode.IsSuccess() == false)
    {
        Helper::ThrowIfNecessary(
            errorCode,
            TracePartitionId,
            ReplicaId,
            L"RestoreCheckpointAsync: Move backup to current.",
            Helper::CheckpointManager);
        throw Exception(Utilities::StatusConverter::Convert(errorCode.ToHResult()));
    }

    StateManagerEventSource::Events->CheckpointManagerRestoreCheckpointEnd(
        TracePartitionId,
        ReplicaId);

    co_return;
}

ktl::Awaitable<void> CheckpointManager::BackupActiveStateProviders(
    /* [in] */ KString const & backupDirectory,
    /* [in] */ CancellationToken const & cancellationToken)
{
    KShared$ApiEntry();

    // Keep the providers and folder names alive until every backup has drained.
    std::vector<Metadata::CSPtr> providers;
    std::vector<KString::SPtr> folders;
    std::vector<Awaitable<void>> tasks;
    try
    {
        providers = GetCopyOrCheckpointActiveList();
        tasks.reserve(providers.size());
        folders.reserve(providers.size());
    }
    catch (std::bad_alloc const&) { throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES); }
    for (auto const& metadata : providers)
    {
        auto id = Helper::StateProviderIDToKStringSPtr(
            *PartitionedReplicaIdentifier, metadata->StateProviderId, Helper::CheckpointManager, GetThisAllocator());
        folders.push_back(KPath::Combine(backupDirectory, *id, GetThisAllocator()));
        Helper::ThrowIfNecessary(Helper::CreateFolder(*folders.back()), TracePartitionId, ReplicaId,
            L"BackupActiveStateProviders: CreateFolder.", Helper::CheckpointManager);
    }
    for (size_t i = 0; i < providers.size(); ++i)
    {
        tasks.push_back(providers[i]->StateProvider->BackupCheckpointAsync(*folders[i], cancellationToken));
    }

    // Wait for all operations to drain.
    try
    {
        co_await TaskUtilities<void>::WhenAll(tasks);
    }
    catch (Exception & exception)
    {
        StateManagerEventSource::Events->CheckpointManagerError(
            TracePartitionId,
            ReplicaId,
            L"BackupActiveStateProviders threw exception during wait on task to complete",
            exception.GetStatus());

        throw;
    }

    co_return;
}

std::vector<Metadata::CSPtr> CheckpointManager::GetPreparedActiveOrDeletedList(
    /* [in] */ MetadataMode::Enum filterMode)
{
    auto const& snapshot = filterMode == MetadataMode::Active ?
        prepareCheckpointActiveMetadataSnapshot_ : prepareCheckpointDeletedMetadataSnapshot_;
    return std::vector<Metadata::CSPtr>(std::from_range, snapshot | std::views::values);
}

std::vector<Metadata::CSPtr> CheckpointManager::GetCopyOrCheckpointActiveList()
{
    std::vector<Metadata::CSPtr> activeStateProviders;
    std::shared_lock guard(checkpointStateLock_);
    activeStateProviders.reserve(copyOrCheckpointMetadataSnapshot_.size());
    for (auto const& [id, metadata] : copyOrCheckpointMetadataSnapshot_)
    {
        if (metadata->MetadataMode == MetadataMode::Active)
        {
            activeStateProviders.push_back(metadata);
        }
    }

    return activeStateProviders;
}

// Used to clean up StateManager.cpt and StateManager.tmp files, when the replica changes role to NONE
// after cleaning the files, the work directory will be deleted too
void CheckpointManager::Clean()
{
    Common::ErrorCode errorCode = StorageFile::Delete(static_cast<wchar_t const *>(*tempCheckpointFilePath_), true);
    if (!errorCode.IsSuccess() && !errorCode.IsErrno(FileNotFound) && !errorCode.IsErrno(PathNotFound))
    {
        Helper::ThrowIfNecessary(
            errorCode,
            TracePartitionId,
            ReplicaId,
            L"Clean: Delete temp file.",
            Helper::CheckpointManager);
        throw Exception(Utilities::StatusConverter::Convert(errorCode.ToHResult()));
    }

    errorCode = StorageFile::Delete(static_cast<wchar_t const *>(*currentCheckpointFilePath_), true);
    if (!errorCode.IsSuccess() && !errorCode.IsErrno(FileNotFound) && !errorCode.IsErrno(PathNotFound))
    {
        Helper::ThrowIfNecessary(
            errorCode,
            TracePartitionId,
            ReplicaId,
            L"Clean: Delete current file.",
            Helper::CheckpointManager);
        throw Exception(Utilities::StatusConverter::Convert(errorCode.ToHResult()));
    }

    // Port Note: Difference with managed.
    // "copyOrCheckpointMetadataSnapshot_" gets cleaned when the MetadataManager is replaced with a new one.
    // In native, since this data structure is in Checkpoint Manager as oppose to MetadataManager, we need to clear it here.
    {
        std::lock_guard guard(checkpointStateLock_);
        copyOrCheckpointMetadataSnapshot_.clear();
    }
}

KString::CSPtr CheckpointManager::GetCheckpointFilePath(/* [in] */ KStringView const & fileName)
{
    KString::SPtr filePath = KPath::Combine(*workFolder_, fileName, GetThisAllocator());
    return filePath.RawPtr();
}

std::vector<Metadata::CSPtr> CheckpointManager::GetOrderedMetadataArray()
{
    // GetCurrentState holds the shared lock. Descending URI order puts children before parents.
    try
    {
        std::vector<Metadata::CSPtr> metadata(std::from_range, copyOrCheckpointMetadataSnapshot_ | std::views::values);
        std::sort(metadata.begin(), metadata.end(), [](auto const& a, auto const& b) {
            return Comparer::Compare(a, b) > 0;
        });
        return metadata;
    }
    catch (std::bad_alloc const&) { throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES); }
}

ktl::Awaitable<void> CheckpointManager::CloseEnumeratorAndThrowIfOnFailureAsync(
    /* [in] */ ktl::StatusCode status,
    /* [in] */ CheckpointFileAsyncEnumerator & enumerator)
{
    KShared$ApiEntry();

    if (!ktl::status::succeeded(status))
    {
        co_await enumerator.CloseAsync();
        Helper::ThrowIfNecessary(
            status,
            TracePartitionId,
            ReplicaId,
            L"CloseEnumeratorAndThrowIfOnFailureAsync: Close enumerator then throw.",
            Helper::CheckpointManager);
    }

    co_return;
}

// Summary: Moves files in managed path into native path.
ktl::StatusCode CheckpointManager::MoveManagedFileIfNecessary(
    /* [in] */ KStringView const & workFolderPath) noexcept
{
    wstring workFolder(workFolderPath);

    wstring searchString;
    searchString.reserve(55);
    Common::StringWriter writer(searchString);
    writer.Write(TracePartitionId.ToString('N'));
    writer.Write(L"_");
    writer.Write(ReplicaId);
    writer.Write(L"_*_*");

    auto files = Common::Directory::Find(workFolder, searchString, 3, false);
    for (wstring file : files)
    {
        wstring endOfFile = file.substr(file.length() - ManagedCurrentCheckpointSuffix.length(), file.length());

        if (endOfFile == ManagedCurrentCheckpointSuffix)
        {
            Common::ErrorCode error = StorageFile::Move(file, static_cast<wchar_t const *>(*currentCheckpointFilePath_), false);
            if (error.IsSuccess() == false)
            {
                return StatusConverter::Convert(error.ToHResult());
            }
        }
        else if (endOfFile == ManagedTmpCheckpointSuffix)
        {
            Common::ErrorCode error = StorageFile::Move(file, static_cast<wchar_t const *>(*tempCheckpointFilePath_), false);
            if (error.IsSuccess() == false)
            {
                return StatusConverter::Convert(error.ToHResult());
            }
        }
        else if (endOfFile == ManagedBackupCheckpointSuffix)
        {
            Common::ErrorCode error = StorageFile::Move(file, static_cast<wchar_t const *>(*backupCheckpointFilePath_), false);
            if (error.IsSuccess() == false)
            {
                return StatusConverter::Convert(error.ToHResult());
            }
        }
    }

    return STATUS_SUCCESS;
}

void CheckpointManager::PopulateSnapshotAndMetadataCollection(
    /* [in][out] */ std::vector<SerializableMetadata::CSPtr> & metadataArray,
    /* [in] */ MetadataMode::Enum filterMode)
{
    ktl::StatusCode status = STATUS_UNSUCCESSFUL;
    auto const& prepareCheckpointSnapshot = filterMode == MetadataMode::Active ?
        prepareCheckpointActiveMetadataSnapshot_ : prepareCheckpointDeletedMetadataSnapshot_;

    for (auto & row : prepareCheckpointSnapshot)
    {
        auto result = copyOrCheckpointMetadataSnapshot_.insert(row);
        ASSERT_IFNOT(
            result.second == true,
            "{0}: PopulateSnapshotAndMetadataCollection: Add StateProvider to the CopyOrCheckpointSnapshot failed, CheckpointLSN: {1}, SPId: {2}, MetadataMode: {3}",
            TraceId,
            prepareCheckpointLSN_,
            row.second->StateProviderId,
            static_cast<int>(filterMode));

        SerializableMetadata::CSPtr serializableMetadataCSPtr = nullptr;
        status = SerializableMetadata::Create(*row.second, GetThisAllocator(), serializableMetadataCSPtr);
        Helper::ThrowIfNecessary(
            status,
            TracePartitionId,
            ReplicaId,
            L"PerformCheckpointAsync: Create SerializableMetadata.",
            Helper::CheckpointManager);

        metadataArray.push_back(std::move(serializableMetadataCSPtr));
    }
}

FABRIC_SEQUENCE_NUMBER CheckpointManager::get_PrepareCheckpointLSN() const
{
    return prepareCheckpointLSN_;
}

CheckpointManager::CheckpointManager(
    /* [in] */ Data::Utilities::PartitionedReplicaId const & partitionedReplicId,
    /* [in] */ ApiDispatcher & apiDispatcher,
    /* [in] */ KStringView const & workFolderPath,
    /* [in] */ KStringView const & replicaFolderPath,
    /* [in] */ SerializationMode::Enum serializationMode)
    : KObject()
    , KShared()
    , PartitionedReplicaTraceComponent(partitionedReplicId)
    , checkpointStateLock_()
    , serializationMode_(serializationMode)
    , apiDispatcherSPtr_(&apiDispatcher)
    , prepareCheckpointActiveMetadataSnapshot_()
    , prepareCheckpointDeletedMetadataSnapshot_()
    , copyOrCheckpointMetadataSnapshot_()
{
    ktl::StatusCode status = STATUS_UNSUCCESSFUL;

    KString::SPtr tmp = nullptr;
    status = KString::Create(tmp, GetThisAllocator(), replicaFolderPath);
    if (ktl::status::succeeded(status) == false)
    {
        SetConstructorStatus(status);
        return;
    }

    workFolder_ = KString::CSPtr(tmp.RawPtr());
    tempCheckpointFilePath_ = GetCheckpointFilePath(TempCheckpointPrefix);
    currentCheckpointFilePath_ = GetCheckpointFilePath(CurrentCheckpointPrefix);
    backupCheckpointFilePath_ = GetCheckpointFilePath(BackupCheckpointPrefix);

    status = MoveManagedFileIfNecessary(workFolderPath);
    if (ktl::status::succeeded(status) == false)
    {
        SetConstructorStatus(status);
        return;
    }
}

CheckpointManager::~CheckpointManager()
{
}
