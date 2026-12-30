// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "StoreTestTypes.h"

import std;
import opensf.common.tracing;

using namespace Data::TStore;
using namespace Data::Utilities;
using namespace TStoreTests;


MockStateManager::MockStateManager(
    /* [in] */ TxnReplicator::ITransactionalReplicator& replicator,
    /* [in] */ Data::StateManager::IStateProvider2Factory& factory)
    : stateProviderSPtr_(nullptr),
    spFactorySPtr_(&factory),
    initializationParameters(nullptr),
    replicatorSPtr_(&replicator)
{
}

MockStateManager::~MockStateManager()
{
}


MockStateManager::SPtr MockStateManager::Create(
    /* [in] */ KAllocator & allocator,
    /* [in] */ TxnReplicator::ITransactionalReplicator & replicator,
    /* [in] */ Data::StateManager::IStateProvider2Factory& factory)
{
    SPtr result = _new(MOCK_SP_TAG, allocator) MockStateManager(replicator, factory);
    THROW_ON_ALLOCATION_FAILURE(result);
    Diagnostics::Validate(result->Status());

    return result;
}

TxnReplicator::Transaction::SPtr MockStateManager::CreateTransaction()
{
    return TxnReplicator::Transaction::CreateTransaction(*replicatorSPtr_, GetThisAllocator());
}

ktl::Awaitable<void> MockStateManager::CommitRemoveAsync(/* [in] */ TxnReplicator::Transaction& txn)
{
    co_await suspend_never();
    txn.Dispose();
}

ktl::Awaitable<void> MockStateManager::CommitAddAsync(/* [in] */ TxnReplicator::Transaction& txn)
{
    KInvariant(stateProviderSPtr_ != nullptr);
    KInvariant(initializationParameters != nullptr);

    // Set up the work folder.
    KGuid fileGuid;
    fileGuid.CreateNew();
    KString::SPtr fileName = nullptr;
    ktl::StatusCode status = KString::Create(fileName, GetThisAllocator(), KStringView::MaxGuidString);
    KInvariant(ktl::status::succeeded(status));
    bool result = fileName->FromGUID(fileGuid);
    KInvariant(result);

    const KStringView fName(*fileName);
    auto currentFolderPath_ = CreateFileString(fName);
    Common::ErrorCode errorCode = Common::Directory::Create2(currentFolderPath_->operator wchar_t const *());
    if (errorCode.IsSuccess() == false)
    {
        throw ktl::Exception(errorCode.ToHResult());
    }

    KWeakRef<ITransactionalReplicator>::SPtr tmpWRef;
    status = replicatorSPtr_->GetWeakIfRef(tmpWRef);
    CODING_ERROR_ASSERT(ktl::status::succeeded(status));

    stateProviderSPtr_->Initialize(*tmpWRef, *currentFolderPath_, nullptr);

    co_await stateProviderSPtr_->OpenAsync(CancellationToken::None);
    co_await stateProviderSPtr_->RecoverCheckpointAsync(CancellationToken::None);
    co_await stateProviderSPtr_->ChangeRoleAsync(FABRIC_REPLICA_ROLE::FABRIC_REPLICA_ROLE_PRIMARY, CancellationToken::None);
    txn.Dispose();
}

ktl::Awaitable<void> MockStateManager::AddAsync(
    /* [in] */ TxnReplicator::Transaction & transaction,
    /* [in] */ KUriView const & stateProviderName,
    /* [in] */ KStringView const & stateProviderType,
    /* [in][optional] */ Data::Utilities::OperationData const * const initializationParam,
    /* [in] */ Common::TimeSpan const & timeout,
    /* [in] */ CancellationToken const & cancellationToken)
{
    (void)transaction;
    (void)timeout;
    (void)cancellationToken;

    KGuid partitionId;
    partitionId.CreateNew();
    std::int64_t replicaId = 0;
    FABRIC_STATE_PROVIDER_ID stateProviderId = 5;

    KUri::CSPtr copyStateProviderName;
    ktl::StatusCode status = KUri::Create(const_cast<KUriView &>(stateProviderName), GetThisAllocator(), (KUri::SPtr&)copyStateProviderName);
    CODING_ERROR_ASSERT(ktl::status::succeeded(status));

    KString::SPtr copystateProviderType = KString::Create(stateProviderType, GetThisAllocator());

    Data::StateManager::FactoryArguments argument(*copyStateProviderName, stateProviderId, *copystateProviderType, partitionId, replicaId, initializationParam);
    TxnReplicator::IStateProvider2::SPtr stateProvider = nullptr;
    status = spFactorySPtr_->Create(argument, stateProvider);
    Diagnostics::Validate(status);

    //save it for commit.
    stateProviderName_ = stateProviderName;
    initializationParameters = initializationParam;
    stateProviderSPtr_ = stateProvider.RawPtr();
    co_await suspend_never();
}

ktl::Awaitable<void> MockStateManager::RemoveAsync(
    /* [in] */ Transaction & transaction,
    /* [in] */ KUriView const & stateProviderName,
    /* [in] */ Common::TimeSpan const & timeout,
    /* [in] */ CancellationToken const & cancellationToken)
{
    (void)timeout;
    (void)stateProviderName;

    co_await stateProviderSPtr_->PrepareForRemoveAsync(transaction, cancellationToken);
    co_return;
}

ktl::Awaitable<void> TStoreTests::MockStateManager::CloseAsync()
{
    co_await stateProviderSPtr_->RemoveStateAsync(CancellationToken::None);
    co_await stateProviderSPtr_->CloseAsync(CancellationToken::None);
    stateProviderSPtr_ = nullptr;
}

KString::CSPtr MockStateManager::CreateFileString(/* [in] */ KStringView const & name)
{
    KString::SPtr fileName;
    KAllocator& allocator = GetThisAllocator();

    auto const currentDirectory = Common::Directory::GetCurrentDirectory();

#if !defined(PLATFORM_UNIX)
    ktl::StatusCode status = KString::Create(fileName, allocator, L"\\??\\");
#else
    ktl::StatusCode status = KString::Create(fileName, allocator, L"");
#endif
    CODING_ERROR_ASSERT(ktl::status::succeeded(status));

    bool concatSuccess = fileName->Concat(currentDirectory.c_str());
    CODING_ERROR_ASSERT(concatSuccess);

    concatSuccess = fileName->Concat(Common::Path::GetPathSeparatorWstr().c_str());
    CODING_ERROR_ASSERT(concatSuccess);

    concatSuccess = fileName->Concat(name);
    CODING_ERROR_ASSERT(concatSuccess);

    return fileName.RawPtr();
}
