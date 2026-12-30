// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "StoreTestTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::TStore;
using namespace TxnReplicator;
using namespace TStoreTests;

MockTransactionalReplicator::MockTransactionalReplicator(/* [in] */ bool hasPersistedState)
    : KAsyncServiceBase()
    , KWeakRefType<MockTransactionalReplicator>()
    , delayAddOperationAndThrow_(false)
    , timeout_(5000)
    , hasPersistedState_(hasPersistedState)
{
    ktl::StatusCode status = Data::Utilities::ReaderWriterAsyncLock::Create(GetThisAllocator(), GetThisAllocationTag(), readerWriterLockSPtr_);
    this->SetConstructorStatus(status);

    status = Data::Utilities::ConcurrentDictionary<std::int64_t, KSharedArray<TestTransactionContext>::SPtr>::Create(
        GetThisAllocator(),
        inflightTransactionMapSPtr_);
    this->SetConstructorStatus(status);

    status = Data::Utilities::ConcurrentDictionary<std::int64_t, IStateProvider2::SPtr>::Create(
        this->GetThisAllocator(),
        stateProvidersSPtr_);
    this->SetConstructorStatus(status);

    status = Data::Utilities::ReaderWriterAsyncLock::Create(GetThisAllocator(), GetThisAllocationTag(), prepareApplyLockSPtr_);

    partition_ = Data::TestCommon::TestStatefulServicePartition::Create(GetThisAllocator());

    secondariesReplicatorSPtr_ = _new(TEST_TAG, GetThisAllocator()) KSharedArray<MockTransactionalReplicator::SPtr>();
    if (!secondariesReplicatorSPtr_)
    {
        this->SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES);
    }

    this->SetConstructorStatus(secondariesReplicatorSPtr_->Status());
}

MockTransactionalReplicator::~MockTransactionalReplicator()
{
   stateProvidersSPtr_ = nullptr;
   //stateProvidersSPtr_->Clear();
}

ktl::StatusCode MockTransactionalReplicator::Create(
   /* [in] */ KAllocator& allocator,
   /* [in] */ bool hasPersistedState,
   /* [out] */ MockTransactionalReplicator::SPtr& result)
{
   ktl::StatusCode status;
   SPtr output = _new(TEST_TAG, allocator) MockTransactionalReplicator(hasPersistedState);

   if (!output)
   {
      return STATUS_INSUFFICIENT_RESOURCES;
   }

   status = output->Status();
   if (!ktl::status::succeeded(status))
   {
      return status;
   }

   result = std::move(output);
   return STATUS_SUCCESS;
}

void MockTransactionalReplicator::Initialize(/* [in] */ PartitionedReplicaId const & traceId)
{
   IVersionProvider::SPtr versionProvider = static_cast<IVersionProvider *>(this);
   ktl::StatusCode status = Data::LoggingReplicator::VersionManagerFactory::Create(traceId, *versionProvider, GetThisAllocator(), versionManager_);
   KInvariant(ktl::status::succeeded(status));
}

void MockTransactionalReplicator::RegisterSecondary(/* [in] */ MockTransactionalReplicator & replicator)
{
    CODING_ERROR_ASSERT(role_ == FABRIC_REPLICA_ROLE_PRIMARY);

    MockTransactionalReplicator::SPtr replicatorSPtr (&replicator);
    ktl::StatusCode status = secondariesReplicatorSPtr_->Append(replicatorSPtr);
    CODING_ERROR_ASSERT(ktl::status::succeeded(status));
}

ktl::Awaitable<void> MockTransactionalReplicator::CommitAsync(/* [in] */ TxnReplicator::Transaction & tx)
   {
    if (role_ == FABRIC_REPLICA_ROLE_PRIMARY)
    {
        co_await ReplicateCommitAsync(tx);
    }

    KSharedArray<TestTransactionContext>::SPtr inflightOperations = nullptr;
    auto transactionExists = inflightTransactionMapSPtr_->TryRemove(tx.TransactionId, inflightOperations);
    KInvariant(transactionExists);

    // Acquire read lock: Multile txn operation can happen at the same time.
    bool isWriteLockAcquired = co_await readerWriterLockSPtr_->AcquireReadLockAsync(INT_MAX);
    KInvariant(isWriteLockAcquired);
    KFinally([&]
    {
        readerWriterLockSPtr_->ReleaseReadLock();
    });

    KArray<TxnReplicator::OperationContext::CSPtr> contexts(GetThisAllocator());

    // todo: Remove the below
    IStateProvider2::SPtr spSPtr = stateProvider_;

    for (std::uint32_t i = 0; i < inflightOperations->Count(); i++)
    {
        auto operation = (*inflightOperations)[i];
        //Data::StateManager::IStateProvider2::SPtr spSPtr = nullptr;
        //bool success = stateProvidersSPtr_->TryGetValue(operation.Name, spSPtr);
        //KInvariant(success);
     
        bool acquired = false;
        if (shouldSynchPrepareAndApply_)
        {
            acquired = co_await prepareApplyLockSPtr_->AcquireReadLockAsync(100);
        }

        KFinally([&] {
            if (acquired)
            {
                prepareApplyLockSPtr_->ReleaseReadLock();
            }
        });

        auto operationContextSPtr = co_await spSPtr->ApplyAsync(
            operation.SequenceNumber,
            tx,
            role_ == FABRIC_REPLICA_ROLE_PRIMARY ? ApplyContext::PrimaryRedo: ApplyContext::SecondaryRedo,
            operation.MetaData.RawPtr(),
            operation.Redo.RawPtr());


        if (operationContextSPtr != nullptr)
        {
            contexts.Append(operationContextSPtr);
        }
    }
}

void MockTransactionalReplicator::ReplicateTransaction(
    /* [in] */ TxnReplicator::Transaction & tx,
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ TestTransactionContext operation)
{
    CODING_ERROR_ASSERT(role_ == FABRIC_REPLICA_ROLE_PRIMARY);

    for (std::uint32_t i = 0; i < secondariesReplicatorSPtr_->Count(); i++)
    {
        (*secondariesReplicatorSPtr_)[i]->AddTransaction(tx, stateProviderId, operation);
    }

    return;
}

ktl::Awaitable<void> MockTransactionalReplicator::ReplicateCommitAsync(/* [in] */ TxnReplicator::Transaction & tx)
{
    CODING_ERROR_ASSERT(role_ == FABRIC_REPLICA_ROLE_PRIMARY);

    for (std::uint32_t i = 0; i < secondariesReplicatorSPtr_->Count(); i++)
    {
        co_await (*secondariesReplicatorSPtr_)[i]->CommitAsync(tx);
    }
}

bool MockTransactionalReplicator::IsReadable()
{
    return isReadable_;
}

bool MockTransactionalReplicator::get_IsReadable() const
{
    return isReadable_;
}

void MockTransactionalReplicator::SetReadable(bool value)
{
    isReadable_ = value;
}

IStatefulPartition::SPtr MockTransactionalReplicator::get_StatefulPartition() const
{
    IStatefulPartition::SPtr statefulServicePartitionSPtr(partition_.RawPtr());
    return statefulServicePartitionSPtr;
}

void MockTransactionalReplicator::SetWriteStatus(/* [in] */ FABRIC_SERVICE_PARTITION_ACCESS_STATUS writeStatus)
{
    partition_->SetWriteStatus(writeStatus);
}

void MockTransactionalReplicator::SetReadStatus(/* [in] */ FABRIC_SERVICE_PARTITION_ACCESS_STATUS readStatus)
{
    partition_->SetReadStatus(readStatus);
}

void MockTransactionalReplicator::ClearSecondary()
{
    secondariesReplicatorSPtr_->Clear();
}

ktl::Awaitable<void> MockTransactionalReplicator::SimulateFalseProgressAsync(/* [in] */ TxnReplicator::TransactionBase& tx)
{
    // Remove the transaction on the Primary - we are simulating false progress, so no operations should be applied.
    KInvariant(role_ == FABRIC_REPLICA_ROLE_PRIMARY);
    KSharedArray<TestTransactionContext>::SPtr inflightOperationArray = nullptr;
    bool success = inflightTransactionMapSPtr_->TryRemove(tx.TransactionId, inflightOperationArray);
    KInvariant(success);

    std::int64_t commitSequenceNumber = IncrementAndGetCommitSequenceNumber();
    tx.CommitSequenceNumber = commitSequenceNumber;

    // Coordinate simulating false progress on all secondaries
    for (std::uint32_t i = 0; i < secondariesReplicatorSPtr_->Count(); i++)
    {
        co_await (*secondariesReplicatorSPtr_)[i]->SimulateSecondaryFalseProgressAsync(tx);
    }
}

ktl::Awaitable<void> MockTransactionalReplicator::SimulateSecondaryFalseProgressAsync(/* [in] */ TxnReplicator::TransactionBase& tx)
{
    KInvariant(role_ != FABRIC_REPLICA_ROLE_PRIMARY);

    KSharedArray<TestTransactionContext>::SPtr inflightOperationArray = nullptr;
    bool success = inflightTransactionMapSPtr_->TryRemove(tx.TransactionId, inflightOperationArray);
    KInvariant(success);

    // First perform forward progress
    KArray<TxnReplicator::OperationContext::CSPtr> contexts(GetThisAllocator());
    IStateProvider2::SPtr spSPtr = stateProvider_;

    for (std::uint32_t i = 0; i < inflightOperationArray->Count(); i++)
    {
        auto operation = (*inflightOperationArray)[i];

        auto operationContextSPtr = co_await spSPtr->ApplyAsync(
            operation.SequenceNumber,
            tx,
            ApplyContext::SecondaryRedo,
            operation.MetaData.RawPtr(),
            operation.Redo.RawPtr());

        if (operationContextSPtr != nullptr)
        {
            contexts.Append(operationContextSPtr);
        }
    }

    // Unlock contexts if given by the state provider
    for (std::uint32_t i = 0; i < contexts.Count(); i++)
    {
        spSPtr->Unlock(*contexts[i]);
    }

    // Undo false progress in reverse order
    contexts.Clear();
    for (std::int32_t i = inflightOperationArray->Count() - 1; i >= 0; i--)
    {
        auto operation = (*inflightOperationArray)[i];

        auto operationContextSPtr = co_await spSPtr->ApplyAsync(
            operation.SequenceNumber,
            tx,
            ApplyContext::SecondaryFalseProgress,
            operation.MetaData.RawPtr(),
            operation.Undo.RawPtr());

        if (operationContextSPtr != nullptr)
        {
            contexts.Append(operationContextSPtr);
        }
    }

    // Unlock contexts if given by the state provider
    for (std::uint32_t i = 0; i < contexts.Count(); i++)
    {
        spSPtr->Unlock(*contexts[i]);
    }
}

ktl::Awaitable<void> MockTransactionalReplicator::OpenAsync()
{
    //todo: open all stateproviders
    co_await stateProvider_->OpenAsync(CancellationToken::None);
    co_await stateProvider_->RecoverCheckpointAsync(CancellationToken::None);
    co_await stateProvider_->ChangeRoleAsync(role_, CancellationToken::None);
}

ktl::Awaitable<void> MockTransactionalReplicator::RemoveStateAndCloseAsync(bool doNotRemoveState)
{
    try
    {
        co_await prepareApplyLockSPtr_->AcquireWriteLockAsync(10'000);
        prepareApplyLockSPtr_->ReleaseWriteLock();
    }
    catch (ktl::Exception const &)
    {
        // Swallow exceptions
    }

    //todo: remove all stateproviders
    co_await stateProvider_->ChangeRoleAsync(FABRIC_REPLICA_ROLE_NONE, CancellationToken::None);

    if (!doNotRemoveState)
    {
       co_await stateProvider_->RemoveStateAsync(CancellationToken::None);
    }

    co_await stateProvider_->CloseAsync(CancellationToken::None);
}

ktl::StatusCode MockTransactionalReplicator::RegisterTransactionChangeHandler(
    /* [in] */ ITransactionChangeHandler& transactionChangeHandler) noexcept
{
    (void)transactionChangeHandler;
    return STATUS_NOT_IMPLEMENTED;
}

ktl::StatusCode MockTransactionalReplicator::UnRegisterTransactionChangeHandler() noexcept
{
    return STATUS_NOT_IMPLEMENTED;
}

ktl::StatusCode MockTransactionalReplicator::RegisterStateManagerChangeHandler(
    /* [in] */ IStateManagerChangeHandler& stateManagerChangeHandler) noexcept
{
    (void)stateManagerChangeHandler;
    return STATUS_NOT_IMPLEMENTED;
}

ktl::StatusCode MockTransactionalReplicator::UnRegisterStateManagerChangeHandler() noexcept
{
    return STATUS_NOT_IMPLEMENTED;
}

ktl::StatusCode MockTransactionalReplicator::CreateTransaction(Transaction::SPtr & result) noexcept
{
    result = Transaction::CreateTransaction(
        *this,
        GetThisAllocator());

    return STATUS_SUCCESS;
}

ktl::StatusCode MockTransactionalReplicator::CreateAtomicOperation(AtomicOperation::SPtr & result) noexcept
{
    result = AtomicOperation::CreateAtomicOperation(
        *this,
        GetThisAllocator());

    return STATUS_SUCCESS;
}

ktl::StatusCode MockTransactionalReplicator::CreateAtomicRedoOperation(AtomicRedoOperation::SPtr & result) noexcept
{
    result = AtomicRedoOperation::CreateAtomicRedoOperation(
        *this,
        GetThisAllocator());

    return STATUS_SUCCESS;
}

ktl::StatusCode MockTransactionalReplicator::SingleOperationTransactionAbortUnlock(
    /* [in] */ std::int64_t stateProviderId,
    OperationContext const & operationContext) noexcept
{
    IStateProvider2::SPtr spSPtr = nullptr;
    bool success = stateProvidersSPtr_->TryGetValue(stateProviderId, spSPtr);
    KInvariant(success);
    spSPtr->Unlock(operationContext);

    return STATUS_SUCCESS;
}

ktl::StatusCode MockTransactionalReplicator::ErrorIfStateProviderIsNotRegistered(
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ std::int64_t transactionId) noexcept
{
    (void)stateProviderId;
    (void)transactionId;
    
    return STATUS_SUCCESS;
}

bool MockTransactionalReplicator::TryGetStateProvider(
    /* [in] */ std::int64_t stateProviderId,
    /* [out] */ IStateProvider2::SPtr& result)
{
    bool success = stateProvidersSPtr_->TryGetValue(stateProviderId, result);
    return success;
}

ktl::Awaitable<void> MockTransactionalReplicator::AddAsync(
    /* [in] */ Transaction& transaction,
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ TxnReplicator::IStateProvider2& stateProvider,
    /* [in][optional] */ Data::Utilities::OperationData const * const initializationParameters)
{
    IStateProvider2::SPtr spSPtr(&stateProvider);
    bool success = stateProvidersSPtr_->TryAdd(stateProviderId, spSPtr);
    KInvariant(success);
    co_await suspend_never();
}

Awaitable<ktl::StatusCode> MockTransactionalReplicator::BeginTransactionAsync(
    /* [in] */ Transaction & transaction,
    /* [in][optional] */ OperationData const * const metaData,
    /* [in][optional] */ OperationData const * const undo,
    /* [in][optional] */ OperationData const * const redo,
    /* [in] */ std::int64_t stateProviderId,
    /* [in][optional] */ OperationContext const * const operationContext,
    /* [out] */ std::int64_t & result) noexcept
{
    ktl::StatusCode status = BeginTransaction(transaction, metaData, undo, redo, stateProviderId, operationContext);
    status = co_await CommitTransactionAsync(transaction, result);
    co_return status;
}

ktl::StatusCode MockTransactionalReplicator::BeginTransaction(
    /* [in] */ Transaction & transaction,
    /* [in][optional] */ OperationData const * const metaData,
    /* [in] */ OperationData const * const undo,
    /* [in] */ OperationData const * const redo,
    /* [in] */ std::int64_t stateProviderId,
    /* [in][optional] */ OperationContext const * const operationContext) noexcept
{
    std::int64_t operationLSN = ++lastLSN_;
    TestTransactionContext operation(operationLSN, metaData, undo, redo, operationContext, stateProviderId);
    AddTransaction(transaction, stateProviderId, operation);
    return STATUS_SUCCESS;
}

ktl::Awaitable<ktl::StatusCode> MockTransactionalReplicator::WaitForTimeoutAndThrowAsync()
{
    ktl::StatusCode status = co_await KTimer::StartTimerAsync(
        this->GetThisAllocator(),
        this->GetThisAllocationTag(),
        timeout_,
        nullptr);
    KInvariant(ktl::status::succeeded(status));
    co_return Data::Utilities::StatusConverter::NoWriteQuorum;
}

ktl::StatusCode MockTransactionalReplicator::AddOperation(
    Transaction & transaction,
    OperationData const * const metaData,
    OperationData const * const undo,
    OperationData const * const redo,
    /* [in] */ std::int64_t stateProviderId,
    OperationContext const * const operationContext) noexcept
{
    if (delayAddOperationAndThrow_)
    {
        if (timeout_ == 0) { std::this_thread::yield(); }
        else { std::this_thread::sleep_for(std::chrono::milliseconds(timeout_)); }
        return Data::Utilities::StatusConverter::NoWriteQuorum;
    }

    std::int64_t operationLSN = ++lastLSN_;
    TestTransactionContext operation(operationLSN, metaData, undo, redo, operationContext, stateProviderId);
    AddTransaction(transaction, stateProviderId, operation);

    return STATUS_SUCCESS;
}

void MockTransactionalReplicator::AddTransaction(
    Transaction & transaction,
    /* [in] */ std::int64_t stateProviderId,
    TestTransactionContext operation)
{
    KSharedArray<TestTransactionContext>::SPtr inflightOperations = nullptr;
    bool itemExists = inflightTransactionMapSPtr_->TryGetValue(transaction.TransactionId, inflightOperations);

    ktl::StatusCode status;
    if (itemExists)
    {
        status = inflightOperations->Append(operation);
        KInvariant(ktl::status::succeeded(status));
    }
    else
    {
        KSharedArray<TestTransactionContext>::SPtr inflightOperationArray = _new(GetThisAllocationTag(), GetThisAllocator())KSharedArray<TestTransactionContext>();
        KInvariant(inflightOperationArray != nullptr);
        KInvariant(ktl::status::succeeded(inflightOperationArray->Status()));

        status = inflightOperationArray->Append(operation);
        KInvariant(ktl::status::succeeded(status));

        bool itemAdded = inflightTransactionMapSPtr_->TryAdd(transaction.TransactionId, inflightOperationArray);
        KInvariant(itemAdded);
    }

    if (role_ == FABRIC_REPLICA_ROLE_PRIMARY)
    {
        ReplicateTransaction(transaction, stateProviderId, operation);
    }
}

Awaitable<ktl::StatusCode> MockTransactionalReplicator::AddOperationAsync(
    AtomicOperation & atomicOperation,
    OperationData const * const metaData,
    OperationData const * const undo,
    OperationData const * const redo,
    /* [in] */ std::int64_t stateProviderId,
    OperationContext const * const operationContext,
    /* [out] */ std::int64_t & lsn) noexcept
{
    lsn = -1;
    //not used in transaction/store 
    (void)atomicOperation;
    (void)metaData;
    (void)undo;
    (void)redo;
    (void)stateProviderId;
    (void)operationContext;
    co_return STATUS_NOT_IMPLEMENTED;
}

Awaitable<ktl::StatusCode> MockTransactionalReplicator::AddOperationAsync(
    AtomicRedoOperation & atomicRedoOperation,
    OperationData const * const metaData,
    OperationData const * const redo,
    /* [in] */ std::int64_t stateProviderId,
    OperationContext const * const operationContext,
    /* [out] */ std::int64_t & lsn) noexcept
{
    lsn = -1;
    //Method no need since atomicRedoOperation is not used in TStore anymore. TStore won't support clearAll method.
    (void)atomicRedoOperation;
    (void)metaData;
    (void)redo;
    (void)stateProviderId;
    (void)operationContext;
    co_return STATUS_NOT_IMPLEMENTED;
}

Awaitable<ktl::StatusCode> MockTransactionalReplicator::CommitTransactionAsync(
    /* [in] */ Transaction & transaction,
    /* [out] */ std::int64_t & lsn) noexcept
{
    lsn = ++lastLSN_;
    transaction.CommitSequenceNumber = lsn;
    co_await CommitAsync(transaction);
    UpdateSecondaryLSN();
    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> MockTransactionalReplicator::AbortTransactionAsync(
    Transaction & transaction,
    /* [out] */ std::int64_t & lsn) noexcept
{
    lsn = -1;
    (void)transaction;
    co_return STATUS_NOT_IMPLEMENTED;
}

Awaitable<ktl::StatusCode> MockTransactionalReplicator::RegisterAsync(/* [out] */ std::int64_t & lsn) noexcept
{
     ITransactionVersionManager::SPtr txnVersionManager = dynamic_cast<ITransactionVersionManager *>(versionManager_.RawPtr());
     co_return co_await txnVersionManager->RegisterAsync(lsn);
}

ktl::StatusCode MockTransactionalReplicator::UnRegister(std::int64_t visibilityVersionNumber) noexcept
{
   ITransactionVersionManager::SPtr txnVersionManager = dynamic_cast<ITransactionVersionManager *>(versionManager_.RawPtr());
   return txnVersionManager->UnRegister(visibilityVersionNumber);
}

Awaitable<ktl::StatusCode> MockTransactionalReplicator::TryRemoveCheckpointAsync(
    std::int64_t checkpointLsnToBeRemoved,
    std::int64_t nextCheckpointLsn) noexcept
{
   return versionManager_->TryRemoveCheckpointAsync(checkpointLsnToBeRemoved, nextCheckpointLsn);
}

ktl::StatusCode MockTransactionalReplicator::TryRemoveVersion(
    std::int64_t stateProviderId,
    std::int64_t commitLsn,
    std::int64_t nextCommitLsn,
    /* [out] */ TryRemoveVersionResult::SPtr & result) noexcept
{
   return versionManager_->TryRemoveVersion(stateProviderId, commitLsn, nextCommitLsn, result);
}

ktl::StatusCode MockTransactionalReplicator::GetLastStableSequenceNumber(/* [out] */ std::int64_t & lsn) noexcept
{
    lsn = 0;
    return STATUS_SUCCESS;
}

ktl::StatusCode MockTransactionalReplicator::GetLastCommittedSequenceNumber(/* [out] */ std::int64_t & lsn) noexcept
{
    lsn = lastLSN_;
    return STATUS_SUCCESS;
}

ktl::StatusCode MockTransactionalReplicator::GetCurrentEpoch(/* [out] */ FABRIC_EPOCH & result) noexcept
{
    FABRIC_EPOCH e = {0, 0};
    result = e;
    return STATUS_SUCCESS;
}

std::int64_t MockTransactionalReplicator::IncrementAndGetCommitSequenceNumber()
{
    KInvariant(role_ == FABRIC_REPLICA_ROLE_PRIMARY);
    auto lsn = ++lastLSN_;
    UpdateSecondaryLSN();
    return lsn;
}

ktl::StatusCode MockTransactionalReplicator::Get(
    /* [in] */ KUriView const & stateProviderName,
    /* [out] */ IStateProvider2::SPtr & stateProvider) noexcept
{
    (void)stateProviderName;
    (void)stateProvider;

    return STATUS_NOT_IMPLEMENTED;
}

Awaitable<ktl::StatusCode> MockTransactionalReplicator::AddAsync(
    /* [in] */ TxnReplicator::Transaction & transaction,
    /* [in] */ KUriView const & stateProviderName,
    /* [in] */ KStringView const & stateProvider,
    /* [in][optional] */ Data::Utilities::OperationData const * const initializationParameters,
    /* [in] */ Common::TimeSpan const & timeout,
    /* [in] */ CancellationToken const & cancellationToken) noexcept
{
    (void)transaction;
    (void)stateProviderName;
    (void)stateProvider;
    (void)initializationParameters;
    (void)timeout;
    (void)cancellationToken;

    co_await suspend_never{};
    co_return STATUS_NOT_IMPLEMENTED;
}

void MockTransactionalReplicator::RegisterStateProvider(
    /* [in] */ KUriView const&  stateProviderName,
    /* [in] */ IStateProvider2& stateProvider)
{
    (void)stateProviderName;

    IStateProvider2::SPtr stateProviderSPtr(&stateProvider);

    //bool add = stateProvidersSPtr_->TryAdd(stateProviderName, stateProviderSPtr);
    //KInvariant(add == true);
    stateProvider_ = stateProviderSPtr;
}

Awaitable<ktl::StatusCode> MockTransactionalReplicator::RemoveAsync(
    /* [in] */ TxnReplicator::Transaction & transaction,
    /* [in] */ KUriView const & stateProviderName,
    /* [in] */ Common::TimeSpan const & timeout,
    /* [in] */ CancellationToken const & cancellationToken) noexcept
{
    (void)transaction;
    (void)stateProviderName;
    (void)timeout;
    (void)cancellationToken;

    co_await suspend_never{};
    co_return STATUS_NOT_IMPLEMENTED;
}

ktl::StatusCode MockTransactionalReplicator::GetVersion(/* [out] */ std::int64_t & version) const noexcept
{
   version = lastLSN_;
   return STATUS_SUCCESS;
}

void MockTransactionalReplicator::UpdateSecondaryLSN()
{
    if (secondariesReplicatorSPtr_ == nullptr)
    {
        return;
    }

    for (std::uint32_t i = 0; i < secondariesReplicatorSPtr_->Count(); i++)
    {
        (*secondariesReplicatorSPtr_)[i]->UpdateLSN(lastLSN_);
    }
}

void MockTransactionalReplicator::UpdateLSN(/* [in] */ std::int64_t lsn)
{
    KInvariant(role_ != FABRIC_REPLICA_ROLE_PRIMARY);
    lastLSN_ = lsn;
}

ktl::Awaitable<ktl::StatusCode> MockTransactionalReplicator::BackupAsync(
    /* [in] */ TxnReplicator::IBackupCallbackHandler & backupCallbackHandler,
    /* [out] */ TxnReplicator::BackupInfo & result) noexcept
{
    ApiEntry();

    co_return co_await BackupAsync(backupCallbackHandler, FABRIC_BACKUP_OPTION_FULL, Common::TimeSpan::FromSeconds(4), CancellationToken::None, result);
}

ktl::Awaitable<ktl::StatusCode> MockTransactionalReplicator::BackupAsync(
    /* [in] */ TxnReplicator::IBackupCallbackHandler & backupCallbackHandler,
    /* [in] */ FABRIC_BACKUP_OPTION backupOption,
    /* [in] */ Common::TimeSpan const & timeout,
    /* [in] */ CancellationToken const & cancellationToken,
    /* [out] */ TxnReplicator::BackupInfo & result) noexcept
{
    (void)result;
    (void)backupCallbackHandler;
    (void)backupOption;
    (void)timeout;
    (void)cancellationToken;

    co_return STATUS_NOT_IMPLEMENTED;
}

ktl::Awaitable<ktl::StatusCode> MockTransactionalReplicator::RestoreAsync(
    /* [in] */ KString const & backupFolder) noexcept
{
    ApiEntry();

    co_return co_await RestoreAsync(backupFolder, FABRIC_RESTORE_POLICY_FORCE, Common::TimeSpan::FromSeconds(4), CancellationToken::None);
}

ktl::Awaitable<ktl::StatusCode> MockTransactionalReplicator::RestoreAsync(
    /* [in] */ KString const & backupFolder,
    /* [in] */ FABRIC_RESTORE_POLICY restorePolicy,
    /* [in] */ Common::TimeSpan const & timeout,
    /* [in] */ CancellationToken const & cancellationToken) noexcept
{
    (void)backupFolder;
    (void)restorePolicy;
    (void)timeout;
    (void)cancellationToken;

    co_return STATUS_NOT_IMPLEMENTED;
}

ktl::StatusCode MockTransactionalReplicator::CreateEnumerator(
    /* [in] */ bool parentsOnly,
    /* [out] */ Data::IEnumerator<Data::KeyValuePair<KUri::CSPtr, IStateProvider2::SPtr>>::SPtr & outEnumerator) noexcept
{
    (void)parentsOnly;
    (void)outEnumerator;
    return STATUS_UNSUCCESSFUL;
}

Awaitable<ktl::StatusCode> MockTransactionalReplicator::GetOrAddAsync(
    /* [in] */ Transaction & transaction,
    /* [in] */ KUriView const & stateProviderName,
    /* [in] */ KStringView const & stateProviderTypeName,
    /* [out] */ IStateProvider2::SPtr & stateProvider,
    /* [out] */ bool & alreadyExist,
    /* [in][optional] */ OperationData const * const initializationParameters,
    /* [in] */ Common::TimeSpan const & timeout,
    /* [in] */ CancellationToken const & cancellationToken) noexcept
{
    (void)transaction;
    (void)stateProviderName;
    (void)stateProviderTypeName;
    (void)stateProvider;
    (void)alreadyExist;
    (void)initializationParameters;
    (void)timeout;
    (void)cancellationToken;

    co_return STATUS_NOT_IMPLEMENTED;
}
