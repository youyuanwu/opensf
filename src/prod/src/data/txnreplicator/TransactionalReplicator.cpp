// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ReplicatorCore.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data;
using namespace Data::Utilities;
using namespace TxnReplicator;

Common::StringLiteral const TraceComponent("TransactionalReplicator");

#define ApiEntry() \
    if (!this->TryAcquireServiceActivity()) \
    { \
        return Data::Utilities::StatusConverter::ObjectClosed;\
    } \
    KFinally([&] \
    { \
        this->ReleaseServiceActivity(); \
    }) \

#define ApiEntryAsync() \
    if (!this->TryAcquireServiceActivity()) \
    { \
        co_return Data::Utilities::StatusConverter::ObjectClosed;\
    } \
    KFinally([&] \
    { \
        this->ReleaseServiceActivity(); \
    }) \

#define ApiEntry_THROW() \
    if (!this->TryAcquireServiceActivity()) \
    { \
        throw Exception(Data::Utilities::StatusConverter::ObjectClosed);\
    } \
    KFinally([&] \
    { \
        this->ReleaseServiceActivity(); \
    }) \

TransactionalReplicator::TransactionalReplicator(
    /* [in] */ PartitionedReplicaId const& traceId,
    /* [in] */ IRuntimeFolders & runtimeFolders,
    /* [in] */ IStatefulPartition & partition,
    /* [in] */ LoggingReplicator::IStateReplicator & stateReplicator,
    /* [in] */ StateManager::IStateProvider2Factory & stateProviderFactoryFunction,
    /* [in] */ TRInternalSettingsSPtr && transactionalReplicatorConfig,
    /* [in] */ SLInternalSettingsSPtr && ktlLoggerSharedLogConfig,
    /* [in] */ Log::LogManager & logManager,
    /* [in] */ IDataLossHandler & dataLossHandler,
    /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
    /* [in] */ bool hasPersistedState)
    : KAsyncServiceBase()
    , KWeakRefType<TransactionalReplicator>()
    , PartitionedReplicaTraceComponent(traceId)
    , transactionalReplicatorConfig_(std::move(transactionalReplicatorConfig))
    , ktlLoggerSharedLogConfig_(std::move(ktlLoggerSharedLogConfig))
    , runtimeFolders_(&runtimeFolders)
    , partition_(&partition)
    , healthClient_(std::move(healthClient))
    , loggingReplicator_(nullptr)
    , loggingReplicatorRecovered_(false)
    , stateProvider_(nullptr)
    , stateManager_(nullptr)
    , stateManagerOpened_(false)
    , perfCounters_(nullptr)
    , testHookContext_()
{
    ktl::StatusCode status = STATUS_SUCCESS;

    TREventSource::Events->Ctor(
        TracePartitionId,
        ReplicaId,
        L"TransactionalReplicator",
        reinterpret_cast<std::uintptr_t>(this));

    perfCounters_ = TRPerformanceCounters::CreateInstance(
        traceId.TracePartitionId.ToString(),
        traceId.ReplicaId);

    status = StateManager::Factory::Create(
        *PartitionedReplicaIdentifier, 
        runtimeFolders,
        partition, 
        stateProviderFactoryFunction, 
        transactionalReplicatorConfig_,
        hasPersistedState,
        GetThisAllocator(), 
        stateManager_);

    THROW_ON_FAILURE(status);

    KString::SPtr workDir;
    status = KString::Create(
        workDir,
        GetThisAllocator(),
        runtimeFolders.get_WorkDirectory());

    THROW_ON_FAILURE(status);

    loggingReplicator_ = LoggingReplicator::Factory::Create(
        *PartitionedReplicaIdentifier,
        runtimeFolders,
        *workDir,
        stateReplicator,
        *stateManager_,
        partition,
        transactionalReplicatorConfig_,
        ktlLoggerSharedLogConfig_,
        logManager,
        dataLossHandler,
        perfCounters_,
        healthClient_,
        *this,
        hasPersistedState,
        GetThisAllocator(),
        stateProvider_);
}

TransactionalReplicator::~TransactionalReplicator()
{
    TREventSource::Events->Dtor(
        TracePartitionId,
        ReplicaId,
        L"TransactionalReplicator",
        reinterpret_cast<std::uintptr_t>(this));

    loggingReplicator_->Dispose();
}

TransactionalReplicator::SPtr TransactionalReplicator::Create(
    /* [in] */ PartitionedReplicaId const& traceId,
    /* [in] */ IRuntimeFolders & runtimeFolders,
    /* [in] */ IStatefulPartition & partition,
    /* [in] */ LoggingReplicator::IStateReplicator & stateReplicator,
    /* [in] */ StateManager::IStateProvider2Factory & stateProviderFactory,
    /* [in] */ TRInternalSettingsSPtr && transactionalReplicatorConfig,
    /* [in] */ SLInternalSettingsSPtr && ktlLoggerSharedLogConfig,
    /* [in] */ Log::LogManager & logManager,
    /* [in] */ IDataLossHandler & dataLossHandler,
    /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
    /* [in] */ bool hasPersistedState,
    /* [in] */ KAllocator& allocator)
{
    TransactionalReplicator::SPtr result = _new(TRANSACTIONALREPLICATOR_TAG, allocator) TransactionalReplicator(
        traceId, 
        runtimeFolders, 
        partition, 
        stateReplicator,
        stateProviderFactory,
        std::move(transactionalReplicatorConfig),
        std::move(ktlLoggerSharedLogConfig),
        logManager,
        dataLossHandler,
        std::move(healthClient),
        hasPersistedState);

    THROW_ON_ALLOCATION_FAILURE(result);

    return result;
}

ktl::StatusCode TransactionalReplicator::RegisterTransactionChangeHandler(
    /* [in] */ ITransactionChangeHandler& transactionChangeHandler) noexcept
{
    return loggingReplicator_->RegisterTransactionChangeHandler(transactionChangeHandler);
}

ktl::StatusCode TransactionalReplicator::UnRegisterTransactionChangeHandler() noexcept
{
    return loggingReplicator_->UnRegisterTransactionChangeHandler();
}

ktl::StatusCode TransactionalReplicator::RegisterStateManagerChangeHandler(
    /* [in] */ IStateManagerChangeHandler& stateManagerChangeHandler) noexcept
{
    return stateManager_->RegisterStateManagerChangeHandler(stateManagerChangeHandler);
}

ktl::StatusCode TransactionalReplicator::UnRegisterStateManagerChangeHandler() noexcept
{
    return stateManager_->UnRegisterStateManagerChangeHandler();
}

Awaitable<ktl::StatusCode> TransactionalReplicator::BackupAsync(
    /* [in] */ IBackupCallbackHandler & backupCallbackHandler,
    /* [out] */ BackupInfo & result) noexcept
{
    ApiEntryAsync();

    ktl::StatusCode status = co_await loggingReplicator_->BackupAsync(backupCallbackHandler, result);

    co_return status;
}

Awaitable<ktl::StatusCode> TransactionalReplicator::BackupAsync(
    /* [in] */ IBackupCallbackHandler & backupCallbackHandler,
    /* [in] */ FABRIC_BACKUP_OPTION backupOption,
    /* [in] */ Common::TimeSpan const & timeout,
    /* [in] */ CancellationToken const & cancellationToken,
    /* [out] */ BackupInfo & result) noexcept
{
    ApiEntryAsync();

    ktl::StatusCode status = co_await loggingReplicator_->BackupAsync(
        backupCallbackHandler,
        backupOption,
        timeout,
        cancellationToken,
        result);

    co_return status;
}

Awaitable<ktl::StatusCode> TransactionalReplicator::RestoreAsync(
    /* [in] */ KString const & backupFolder) noexcept
{
    ApiEntryAsync();

    ktl::StatusCode status = co_await loggingReplicator_->RestoreAsync(backupFolder);

    co_return status;
}

Awaitable<ktl::StatusCode> TransactionalReplicator::RestoreAsync(
    /* [in] */ KString const & backupFolder,
    /* [in] */ FABRIC_RESTORE_POLICY restorePolicy,
    /* [in] */ Common::TimeSpan const & timeout,
    /* [in] */ CancellationToken const & cancellationToken) noexcept
{
    ApiEntryAsync();

    ktl::StatusCode status = co_await loggingReplicator_->RestoreAsync(backupFolder, restorePolicy, timeout, cancellationToken);

    co_return status;
}

void TransactionalReplicator::Test_SetTestHookContext(TestHooks::TestHookContext const & testHookContext)
{
    testHookContext_ = testHookContext;

    if (stateProvider_)
    {
        stateProvider_->Test_SetTestHookContext(testHookContext);
    }
}

TestHooks::TestHookContext const & TransactionalReplicator::Test_GetTestHookContext()
{
    return testHookContext_;
}

Awaitable<ktl::StatusCode> TransactionalReplicator::OpenAsync()
{
    kservice::OpenAwaiter::SPtr openAwaiter;
    kservice::OpenAwaiter::Create(GetThisAllocator(), GetThisAllocationTag(), *this, openAwaiter);

    // Finish opening the transactional replicator and then do recovery because state providers might call into TR during recovery
    // Without the open completed, any API Entry fails. An example of an API during recovery is TryRemoveVersion
    ktl::StatusCode status = co_await *openAwaiter;

    CO_RETURN_ON_FAILURE(status);

    RecoveryInformation recoveryInformation;
    status = co_await loggingReplicator_->OpenAsync(recoveryInformation);

    if (!ktl::status::succeeded(status))
    {
        TREventSource::Events->Exception(
            TracePartitionId,
            ReplicaId,
            L"LoggingReplicator OpenAsync",
            status,
            L"");

        co_await CloseAsync();
        co_return status;
    }

    ASSERT_IFNOT(
        recoveryInformation.ShouldRemoveLocalStateDueToIncompleteRestore == false ||
        recoveryInformation.LogCompleteCheckpointAfterRecovery == false,
        "{0}:  TransactionalReplicator::OpenAsync: recoveryInformation.ShouldRemoveLocalStateDueToIncompleteRestore == false || recoveryInformation.LogCompleteCheckpointAfterRecovery == false",
        TraceId);

    status = co_await stateManager_->OpenAsync(
        recoveryInformation.LogCompleteCheckpointAfterRecovery,
        recoveryInformation.ShouldRemoveLocalStateDueToIncompleteRestore,
        CancellationToken::None);

    if (!ktl::status::succeeded(status))
    {
        TREventSource::Events->Exception(
            TracePartitionId,
            ReplicaId,
            L"StateManager OpenAsync",
            status,
            L"");

        co_await CloseAsync();
        co_return status;
    }
    else 
    {
        stateManagerOpened_ = true;
    }
        
    if (!recoveryInformation.ShouldSkipRecoveryDueToIncompleteChangeRoleNone)
    {
        status = co_await loggingReplicator_->PerformRecoveryAsync(recoveryInformation);

        if (ktl::status::succeeded(status))
        {
            loggingReplicatorRecovered_ = true;
        }
    }
    else
    {
        TREventSource::Events->SkippingRecovery(
            TracePartitionId,
            ReplicaId);
    }

    if (!ktl::status::succeeded(status))
    {
        co_await CloseAsync();
    }
    
    co_return status;
}

Awaitable<ktl::StatusCode> TransactionalReplicator::CloseAsync()
{
    // This cosharedapi entry is needed because abort() spawns this and does not block the thread to wait for completion
    // This can cause nullref in the replicator as no one will be keep it alive
    KCoShared$ApiEntry()

    TREventSource::Events->CloseAsync(
        TracePartitionId,
        ReplicaId);
    //
    // Close the logging replicator before invoking Close on transactional replicator to ensure that any pending activity inside the replicator
    // completes. Without this, the activity count in the TR may never reach 0 because a pending commit may not have been processed due to failure to issue a barrier.
    //

    // Close the replicator only if it successfully recovered. Otherwise, just dispose the replicator
    ktl::StatusCode status = STATUS_SUCCESS;

    if (loggingReplicatorRecovered_)
    {
        status = co_await loggingReplicator_->CloseAsync();
    }

    if (!ktl::status::succeeded(status))
    {
        TREventSource::Events->Exception(
            TracePartitionId,
            ReplicaId,
            L"LoggingReplicator CloseAsync",
            status,
            L"");
    }

    loggingReplicator_->Dispose();

    kservice::CloseAwaiter::SPtr closeAwaiter;
    kservice::CloseAwaiter::Create(GetThisAllocator(), GetThisAllocationTag(), *this, closeAwaiter);

    status = co_await *closeAwaiter;

    co_return status;
}

void TransactionalReplicator::Abort()
{ 
    TREventSource::Events->Abort(
        TracePartitionId,
        ReplicaId);

    Awaitable<ktl::StatusCode> task = CloseAsync();
    ToTask(task);
}

Awaitable<ktl::StatusCode> TransactionalReplicator::ChangeRoleAsync(/* [in] */ FABRIC_REPLICA_ROLE newRole)
{
    TREventSource::Events->ChangeRole(
        TracePartitionId,
        ReplicaId,
        loggingReplicator_->Role,
        newRole);

    ApiEntryAsync();

    ktl::StatusCode status = STATUS_SUCCESS;

    try
    {
        // Step 2 and 3: Invoke the change role on the logging replicator and state manager
        switch (newRole)
        {
        case FABRIC_REPLICA_ROLE_PRIMARY:
            status = co_await loggingReplicator_->BecomePrimaryAsync(false);

            if (!ktl::status::succeeded(status))
            {
                break;
            }

            co_await stateManager_->ChangeRoleAsync(newRole, CancellationToken::None);
            break;
        case FABRIC_REPLICA_ROLE_IDLE_SECONDARY:
            status = co_await loggingReplicator_->BecomeIdleSecondaryAsync();

            if (!ktl::status::succeeded(status))
            {
                break;
            }

            co_await stateManager_->ChangeRoleAsync(newRole, CancellationToken::None);
            break;
        case FABRIC_REPLICA_ROLE_ACTIVE_SECONDARY:
        {
            ILoggingReplicator::StateManagerBecomeSecondaryDelegate stateManagerBecomeSecondaryDelegate;
            stateManagerBecomeSecondaryDelegate.Bind(this, &TransactionalReplicator::InvokeStateManagerChangeRoleDelegate);
            status = co_await loggingReplicator_->BecomeActiveSecondaryAsync(stateManagerBecomeSecondaryDelegate);
            break;
        }
        case FABRIC_REPLICA_ROLE_NONE:
            status = co_await loggingReplicator_->BecomeNoneAsync();

            if (!ktl::status::succeeded(status))
            {
                break;
            }

            co_await stateManager_->ChangeRoleAsync(newRole, CancellationToken::None);

            status = co_await loggingReplicator_->DeleteLogAsync();

            if (!ktl::status::succeeded(status))
            {
                break;
            }

            break;
        default:
            ASSERT_IFNOT(
                false,
                "{0}: TransactionalReplicator ChangeRole to an unexpected role {1}",
                TraceId,
                newRole);
        }
    }
    catch (Exception const & e)
    {
        status = e.GetStatus();
    }

    if (!ktl::status::succeeded(status))
    {
        TREventSource::Events->Exception(
            TracePartitionId,
            ReplicaId,
            L"ChangeRoleAsync",
            status,
            L"Reporting fault transient.");

        partition_->ReportFault(FABRIC_FAULT_TYPE_TRANSIENT);
    }

    co_return status;
}

Awaitable<ktl::StatusCode> TransactionalReplicator::InvokeStateManagerChangeRoleDelegate(FABRIC_REPLICA_ROLE newRole, CancellationToken cancellationToken) noexcept
{
    ktl::StatusCode status = STATUS_SUCCESS;

    try
    {
        co_await stateManager_->ChangeRoleAsync(newRole, cancellationToken);
    }
    catch (Exception const & e)
    {
        status = e.GetStatus();
    }

    co_return status;
}

void TransactionalReplicator::OnServiceOpen()
{
    OnServiceOpenAsync();
}

void TransactionalReplicator::OnServiceClose()
{
    OnServiceCloseAsync();
}

Task TransactionalReplicator::OnServiceOpenAsync() noexcept
{
    TREventSource::Events->OnServiceOpenAsync(
        TracePartitionId,
        ReplicaId);

    SetDeferredCloseBehavior();

    stateManager_->Initialize(
        *this,
        *loggingReplicator_);

    bool isCompletionAccepted = CompleteOpen(STATUS_SUCCESS);
    ASSERT_IFNOT(isCompletionAccepted == true, "Could not open transactional replicator");
    
    co_return;
}

Task TransactionalReplicator::OnServiceCloseAsync() noexcept
{ 
    TREventSource::Events->OnServiceCloseAsync(
        TracePartitionId,
        ReplicaId);

    ktl::StatusCode status = STATUS_SUCCESS;
    
    if (stateManagerOpened_)
    {
        status = co_await stateManager_->CloseAsync(CancellationToken::None);
    }

    if (ktl::status::succeeded(status) == false)
    {
        TREventSource::Events->Exception(
            TracePartitionId,
            ReplicaId,
            L"StateManager CloseAsync",
            status,
            L"Closing KAsyncServiceBase");
    }

    bool isCompletionAccepted = CompleteClose(status);

    ASSERT_IFNOT(isCompletionAccepted == true, "Could not close transanctional replicator");

    co_return;
}

Awaitable<ktl::StatusCode> TransactionalReplicator::TryRemoveCheckpointAsync(
    /* [in] */ std::int64_t checkpointLsnToBeRemoved,
    /* [in] */ std::int64_t nextCheckpointLsn) noexcept
{
    ApiEntryAsync();
    
    ktl::StatusCode status = co_await loggingReplicator_->TryRemoveCheckpointAsync(checkpointLsnToBeRemoved, nextCheckpointLsn);

    co_return status;
}

ktl::StatusCode TransactionalReplicator::TryRemoveVersion(
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ std::int64_t commitLsn,
    /* [in] */ std::int64_t nextCommitLsn,
    /* [out] */ TryRemoveVersionResult::SPtr & result) noexcept
{
    ApiEntry();
    return loggingReplicator_->TryRemoveVersion(stateProviderId, commitLsn, nextCommitLsn, result);
}

Awaitable<ktl::StatusCode> TransactionalReplicator::RegisterAsync(/* [out] */ std::int64_t & lsn) noexcept
{
    ApiEntryAsync();
    
    ktl::StatusCode status = co_await loggingReplicator_->RegisterAsync(lsn);

    co_return status;
}

ktl::StatusCode TransactionalReplicator::UnRegister(/* [in] */ std::int64_t visibilityVersionNumber) noexcept
{
    ApiEntry();
    return loggingReplicator_->UnRegister(visibilityVersionNumber);
}

FABRIC_REPLICA_ROLE TransactionalReplicator::get_Role() const
{
    return loggingReplicator_->Role;
}

ktl::StatusCode TransactionalReplicator::CreateTransaction(Transaction::SPtr & result) noexcept
{
    ApiEntry();

    result = Transaction::CreateTransaction(
        *this,
        GetThisAllocator());

    return STATUS_SUCCESS;
}

ktl::StatusCode TransactionalReplicator::CreateAtomicOperation(AtomicOperation::SPtr & result) noexcept
{
    ApiEntry();

    result = AtomicOperation::CreateAtomicOperation(
        *this,
        GetThisAllocator());

    return STATUS_SUCCESS;
}

ktl::StatusCode TransactionalReplicator::CreateAtomicRedoOperation(AtomicRedoOperation::SPtr & result) noexcept
{
    ApiEntry();

    result = AtomicRedoOperation::CreateAtomicRedoOperation(
        *this,
        GetThisAllocator());

    return STATUS_SUCCESS;
}

ktl::StatusCode TransactionalReplicator::SingleOperationTransactionAbortUnlock(
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ OperationContext const & operationContext) noexcept
{
    ApiEntry();

    stateManager_->SingleOperationTransactionAbortUnlock(stateProviderId, operationContext);

    return STATUS_SUCCESS;
}

ktl::StatusCode TransactionalReplicator::ErrorIfStateProviderIsNotRegistered(
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ std::int64_t transactionId) noexcept
{
    ApiEntry();

    return stateManager_->ErrorIfStateProviderIsNotRegistered(stateProviderId, transactionId);
}

ktl::StatusCode TransactionalReplicator::BeginTransaction(
    /* [in] */ Transaction & transaction,
    /* [in][optional] */ Utilities::OperationData const * const metaData,
    /* [in][optional] */ Utilities::OperationData const * const undo,
    /* [in][optional] */ Utilities::OperationData const * const redo,
    /* [in] */ std::int64_t stateProviderId,
    /* [in][optional] */ OperationContext const * const operationContext) noexcept
{
    ApiEntry();

    return stateManager_->BeginTransaction(
        transaction,
        stateProviderId,
        metaData,
        undo,
        redo,
        operationContext);
}

Awaitable<ktl::StatusCode> TransactionalReplicator::BeginTransactionAsync(
    /* [in] */ Transaction & transaction,
    /* [in][optional] */ Utilities::OperationData const * const metaData,
    /* [in][optional] */ Utilities::OperationData const * const undo,
    /* [in][optional] */ Utilities::OperationData const * const redo,
    /* [in] */ std::int64_t stateProviderId,
    /* [in][optional] */ OperationContext const * const operationContext,
    /* [out] */ std::int64_t & commitLsn) noexcept
{
    ApiEntryAsync();

    ktl::StatusCode status = co_await stateManager_->BeginTransactionAsync(
        transaction,
        stateProviderId,
        metaData,
        undo,
        redo,
        operationContext,
        commitLsn);

    co_return status;
}

ktl::StatusCode TransactionalReplicator::AddOperation(
    /* [in] */ Transaction & transaction,
    /* [in][optional] */ Utilities::OperationData const * const metaData,
    /* [in][optional] */ Utilities::OperationData const * const undo,
    /* [in][optional] */ Utilities::OperationData const * const redo,
    /* [in] */ std::int64_t stateProviderId,
    /* [in][optional] */ OperationContext const * const operationContext) noexcept
{
    ApiEntry();

    return stateManager_->AddOperation(
        transaction,
        stateProviderId,
        metaData,
        undo,
        redo,
        operationContext);
}

Awaitable<ktl::StatusCode> TransactionalReplicator::AddOperationAsync(
    /* [in] */ AtomicOperation & atomicOperation,
    /* [in][optional] */ Utilities::OperationData const * const metaData,
    /* [in][optional] */ Utilities::OperationData const * const undo,
    /* [in][optional] */ Utilities::OperationData const * const redo,
    /* [in] */ std::int64_t stateProviderId,
    /* [in][optional] */ OperationContext const * const operationContext,
    /* [out] */ std::int64_t & commitLsn) noexcept
{
    ApiEntryAsync();

    ktl::StatusCode status = co_await stateManager_->AddOperationAsync(
        atomicOperation,
        stateProviderId,
        metaData,
        undo,
        redo,
        operationContext,
        commitLsn);

    co_return status;
}

Awaitable<ktl::StatusCode> TransactionalReplicator::AddOperationAsync(
    /* [in] */ AtomicRedoOperation & atomicRedoOperation,
    /* [in][optional] */ Utilities::OperationData const * const metaData,
    /* [in][optional] */ Utilities::OperationData const * const redo,
    /* [in] */ std::int64_t stateProviderId,
    /* [in][optional] */ OperationContext const * const operationContext,
    /* [out] */ std::int64_t & commitLsn) noexcept
{
    ApiEntryAsync();

    ktl::StatusCode status = co_await stateManager_->AddOperationAsync(
        atomicRedoOperation,
        stateProviderId,
        metaData,
        redo,
        operationContext,
        commitLsn);

    co_return status;
}

Awaitable<ktl::StatusCode> TransactionalReplicator::CommitTransactionAsync(
    /* [in] */ Transaction & transaction,
    /* [out] */ std::int64_t & commitLsn) noexcept
{
    ApiEntryAsync();

    ktl::StatusCode status = co_await loggingReplicator_->CommitTransactionAsync(transaction, commitLsn);

    co_return status;
}

Awaitable<ktl::StatusCode> TransactionalReplicator::AbortTransactionAsync(
    /* [in] */ Transaction & transaction,
    /* [out] */ std::int64_t & abortLsn) noexcept
{
    ApiEntryAsync();

    ktl::StatusCode status = co_await loggingReplicator_->AbortTransactionAsync(transaction, abortLsn);

    co_return status;
}

ktl::StatusCode TransactionalReplicator::Get(
    /* [in] */ KUriView const & stateProviderName,
    /* [out] */ IStateProvider2::SPtr & stateProvider) noexcept
{
    ApiEntry();

    return stateManager_->Get(
        stateProviderName,
        stateProvider);
}

Awaitable<ktl::StatusCode> TransactionalReplicator::AddAsync(
    /* [in] */ Transaction & transaction,
    /* [in] */ KUriView const & stateProviderName,
    /* [in] */ KStringView const & stateProvider,
    /* [in][optional] */ OperationData const * const initializationParameters,
    /* [in] */ Common::TimeSpan const & timeout,
    /* [in] */ CancellationToken const & cancellationToken) noexcept
{
    ApiEntryAsync();

    ktl::StatusCode status = co_await stateManager_->AddAsync(
        transaction,
        stateProviderName,
        stateProvider,
        initializationParameters,
        timeout,
        cancellationToken);

    co_return status;
}

Awaitable<ktl::StatusCode> TransactionalReplicator::RemoveAsync(
    /* [in] */ Transaction & transaction,
    /* [in] */ KUriView const & stateProviderName,
    /* [in] */ Common::TimeSpan const & timeout,
    /* [in] */ CancellationToken const & cancellationToken) noexcept
{
    ApiEntryAsync();

    ktl::StatusCode status = co_await stateManager_->RemoveAsync(
        transaction,
        stateProviderName,
        timeout,
        cancellationToken);

    co_return status;
}

ktl::StatusCode TransactionalReplicator::CreateEnumerator(
    /* [in] */ bool parentsOnly,
    /* [out] */ IEnumerator<KeyValuePair<KUri::CSPtr, IStateProvider2::SPtr>>::SPtr & outEnumerator) noexcept
{
    ApiEntry();

    return stateManager_->CreateEnumerator(parentsOnly, outEnumerator);
}

Awaitable<ktl::StatusCode> TransactionalReplicator::GetOrAddAsync(
    /* [in] */ Transaction & transaction,
    /* [in] */ KUriView const& stateProviderName,
    /* [in] */ KStringView const & stateProviderTypeName,
    /* [out] */ IStateProvider2::SPtr & stateProvider,
    /* [out] */ bool & alreadyExist,
    /* [in][optional] */ OperationData const * const initializationParameters,
    /* [in] */ Common::TimeSpan const & timeout,
    /* [in] */ CancellationToken const & cancellationToken) noexcept
{
    ApiEntryAsync();

    CancellationToken tmpCancellationToken(cancellationToken);

    ktl::StatusCode status = co_await stateManager_->GetOrAddAsync(
        transaction,
        stateProviderName,
        stateProviderTypeName,
        stateProvider,
        alreadyExist,
        initializationParameters,
        timeout,
        tmpCancellationToken);

    co_return status;
}

bool TransactionalReplicator::get_IsReadable() const noexcept
{
    return loggingReplicator_->IsReadable();
}

bool TransactionalReplicator::get_HasPersistedState() const noexcept
{
    return loggingReplicator_->HasPersistedState;
}


IStatefulPartition::SPtr TransactionalReplicator::get_StatefulPartition() const
{
    return partition_;
}

ktl::StatusCode TransactionalReplicator::GetLastStableSequenceNumber(/* [out] */ std::int64_t & lsn) noexcept
{
    ApiEntry();

    return loggingReplicator_->GetLastStableSequenceNumber(lsn);
}

ktl::StatusCode TransactionalReplicator::GetLastCommittedSequenceNumber(/* [out] */ std::int64_t & lsn) noexcept
{
    ApiEntry();

    return loggingReplicator_->GetLastCommittedSequenceNumber(lsn);
}

ktl::StatusCode TransactionalReplicator::GetCurrentEpoch(/* [out] */ FABRIC_EPOCH & result) noexcept
{
    ApiEntry();

    return loggingReplicator_->GetCurrentEpoch(result);
}

ktl::StatusCode TransactionalReplicator::Test_RequestCheckpointAfterNextTransaction() noexcept
{
    ApiEntry();

    return loggingReplicator_->Test_RequestCheckpointAfterNextTransaction();
}

ktl::StatusCode TransactionalReplicator::Test_GetPeriodicCheckpointAndTruncationTimestampTicks(
    /* [out] */ std::int64_t & lastPeriodicCheckpointTimeTicks,
    /* [out] */ std::int64_t & lastPeriodicTruncationTimeTicks) noexcept
{
    return loggingReplicator_->Test_GetPeriodicCheckpointAndTruncationTimestampTicks(
        lastPeriodicCheckpointTimeTicks,
        lastPeriodicTruncationTimeTicks);
}