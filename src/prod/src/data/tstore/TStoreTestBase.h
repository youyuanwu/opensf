// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#define STORETESTBASE_TAG 'tbTS'

namespace TStoreTests
{
    using namespace ktl;
    using namespace Data;
    using namespace Data::TStore;
    using namespace Data::Utilities;
    using namespace TxnReplicator;

    template<typename TKey, typename TValue, typename TKeyComparer, typename TKeySerializer, typename TValueSerializer>
    class TStoreTestBase
    {
    public:
        const Common::TimeSpan DefaultTimeout = Common::TimeSpan::FromSeconds(4);

        typedef KDelegate<bool(TValue & one, TValue & two)> ValueEqualityFunctionType;

        __declspec(property(get = get_Replicator)) KSharedPtr<MockTransactionalReplicator> Replicator;
        KSharedPtr<MockTransactionalReplicator> get_Replicator() const
        {
            return mockReplicatorSPtr_;
        }

        __declspec(property(get = get_Store)) KSharedPtr<Data::TStore::Store<TKey, TValue>> Store;
        KSharedPtr<Data::TStore::Store<TKey, TValue>> get_Store() const
        {
            return storeSPtr_;
        }

        __declspec(property(get = get_Stores)) KSharedPtr<KSharedArray<KSharedPtr<Data::TStore::Store<TKey, TValue>>>> Stores;
        KSharedPtr<KSharedArray<KSharedPtr<Data::TStore::Store<TKey, TValue>>>> get_Stores() const
        {
            return storesSPtr_;
        }

        __declspec(property(get = get_SecondaryReplicators)) KSharedPtr<KSharedArray<MockTransactionalReplicator::SPtr>> SecondaryReplicators;
        KSharedPtr<KSharedArray<MockTransactionalReplicator::SPtr>> get_SecondaryReplicators() const
        {
            return secondariesReplicatorSPtr_;
        }

        void SetupKtl()
        {
            ktl::StatusCode status;
            status = KtlSystem::Initialize(false, &ktlSystem_);
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));
            ktlSystem_->SetStrictAllocationChecks(true);
            ktlInitialized_ = true;
        }

        virtual void Setup(
            std::uint32_t replicaCount = 1,
            KDelegate<std::uint32_t(const TKey & Key)> hashFunc = DefaultHash,
            KString::CSPtr startDirectory = nullptr,
            bool hasPersistedState = true)
        {
            CODING_ERROR_ASSERT(replicaCount >= 1);
            ktl::StatusCode status;

            if (!ktlInitialized_)
            {
                SetupKtl();
            }

            storesSPtr_ = _new(STORETESTBASE_TAG, GetAllocator()) KSharedArray<KSharedPtr<Data::TStore::Store<TKey, TValue>>>();
            secondaryStoresSPtr_ = _new(STORETESTBASE_TAG, GetAllocator()) KSharedArray<KSharedPtr<Data::TStore::Store<TKey, TValue>>>();
            secondariesReplicatorSPtr_ = _new(STORETESTBASE_TAG, GetAllocator()) KSharedArray<MockTransactionalReplicator::SPtr>();


            hashFunction_ = hashFunc;
            KUriView name(L"fabric:/Store");

            //create primary replicator
            mockReplicatorSPtr_ = CreateMockReplicator(FABRIC_REPLICA_ROLE_PRIMARY, hasPersistedState);
            mockReplicatorSPtr_->SetReadable(true);

            // Set up the work folder.
            KString::CSPtr currentFolderPath = nullptr;

            if (hasPersistedState == false)
            {
                // Volatile store scenario
                // Create a filename for compatibility with existing APIs. 
                KString::SPtr fileName = CreateGuidString();
                currentFolderPath = CreateFileString(*fileName);
            }
            else if (startDirectory != nullptr)
            {
                currentFolderPath = startDirectory;
            }
            else
            {
                currentFolderPath = CreateTempDirectory();
            }

            KWeakRef<ITransactionalReplicator>::SPtr tmpWRef;
            status = mockReplicatorSPtr_->ITransactionalReplicator::GetWeakIfRef(tmpWRef);
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));

            // Instantiate primary
            storeSPtr_ = CreateStore(*tmpWRef, name, 5, *currentFolderPath, nullptr, nullptr);
            IStateProvider2::SPtr stateProviderSPtr(storeSPtr_.RawPtr());
            mockReplicatorSPtr_->RegisterStateProvider(storeSPtr_->Name, *stateProviderSPtr);
            storesSPtr_->Append(storeSPtr_);
            SyncAwait(mockReplicatorSPtr_->OpenAsync());

            //create secondary replicator and stores.
            for (std::uint32_t i = 0; i < replicaCount - 1; i++)
            {
                KString::CSPtr secondaryFolderPath = hasPersistedState ? CreateTempDirectory() : currentFolderPath;
                CreateSecondary(name, 5, *secondaryFolderPath, nullptr, nullptr, mockReplicatorSPtr_->HasPeristedState ,FABRIC_REPLICA_ROLE_ACTIVE_SECONDARY);
            }
        }

        void Cleanup(bool removeStateForStores = true)
        {
           //close all secondaries.
           for (std::uint32_t i = 0; i < secondariesReplicatorSPtr_->Count(); i++)
           {
              SyncAwait((*secondariesReplicatorSPtr_)[i]->RemoveStateAndCloseAsync(!removeStateForStores));
           }

           //close primary.
           SyncAwait(mockReplicatorSPtr_->RemoveStateAndCloseAsync(!removeStateForStores));

           storeSPtr_ = nullptr;
           secondaryStoresSPtr_ = nullptr;
           secondariesReplicatorSPtr_ = nullptr;
           storesSPtr_ = nullptr;
           mockReplicatorSPtr_ = nullptr;
           ktlSystem_->Shutdown();
        };

        // For tests that call Close manually
        // Responsibility of the test to clean up files
        void CleanupWithoutClose()
        {
           storeSPtr_ = nullptr;
           secondaryStoresSPtr_ = nullptr;
           secondariesReplicatorSPtr_ = nullptr;
           storesSPtr_ = nullptr;
           mockReplicatorSPtr_ = nullptr;
           ktlSystem_->Shutdown();
        }

      ktl::Awaitable<void> ChangeRole(
          /* [in] */ Data::TStore::Store<TKey, TValue>& store,
          /* [in] */ FABRIC_REPLICA_ROLE newRole)
      {
          co_await store.ChangeRoleAsync(newRole, ktl::CancellationToken::None);
      }

      Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyAddOperationAsync(
          /* [in] */ Data::TStore::Store<TKey, TValue>& store,
          /* [in] */ TKey key,
          /* [in] */ TValue value,
          /* [in] */ std::int64_t commitSequenceNumber,
          /* [in] */ TxnReplicator::ApplyContext::Enum applyContext)
      {
          auto transactionSPtr = Transaction::CreateTransaction(*mockReplicatorSPtr_, GetAllocator());

          auto keyBytes = store.GetKeyBytes(key);
          auto valueBytes = store.GetValueBytes(value);

          KSharedPtr<MetadataOperationDataKV<TKey, TValue> const> metadataKCSPtr = nullptr;
          ktl::StatusCode status = MetadataOperationDataKV<TKey, TValue>::Create(
              key,
              value,
              Constants::SerializedVersion,
              StoreModificationType::Enum::Add,
              transactionSPtr->TransactionId,
              keyBytes,
              GetAllocator(),
              metadataKCSPtr);
          Diagnostics::Validate(status);

          RedoUndoOperationData::SPtr redoDataSPtr = nullptr;
          status = RedoUndoOperationData::Create(GetAllocator(), valueBytes, nullptr, redoDataSPtr);
          Diagnostics::Validate(status);

          OperationData::CSPtr metadataCSPtr = static_cast<const OperationData* const>(metadataKCSPtr.RawPtr());

          transactionSPtr->CommitSequenceNumber = commitSequenceNumber;
          auto result = co_await store.ApplyAsync(commitSequenceNumber, *transactionSPtr, applyContext, metadataCSPtr.RawPtr(), redoDataSPtr.RawPtr());
          co_return result;
      }

      Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyRemoveOperationAsync(
          /* [in] */ Data::TStore::Store<TKey, TValue>& store,
          /* [in] */ TKey key,
          /* [in] */ TValue value,
          /* [in] */ std::int64_t commitSequenceNumber,
          /* [in] */ TxnReplicator::ApplyContext::Enum applyContext)
      {
          auto transactionSPtr = Transaction::CreateTransaction(*mockReplicatorSPtr_, GetAllocator());

          auto keyBytes = store.GetKeyBytes(key);
          auto valueBytes = store.GetValueBytes(value);

          KSharedPtr<MetadataOperationDataK<TKey> const> metadataKCSPtr = nullptr;
          ktl::StatusCode status = MetadataOperationDataK<TKey>::Create(
              key,
              Constants::SerializedVersion,
              StoreModificationType::Enum::Remove,
              transactionSPtr->TransactionId,
              keyBytes,
              GetAllocator(),
              metadataKCSPtr);
          Diagnostics::Validate(status);

          RedoUndoOperationData::SPtr redoDataSPtr = nullptr;
          status = RedoUndoOperationData::Create(GetAllocator(), valueBytes, nullptr, redoDataSPtr);
          Diagnostics::Validate(status);

          OperationData::SPtr redoSPtr = redoDataSPtr.DownCast<OperationData>();
          OperationData::CSPtr metadataCSPtr = static_cast<const OperationData* const>(metadataKCSPtr.RawPtr());

          transactionSPtr->CommitSequenceNumber = commitSequenceNumber;
          return store.ApplyAsync(commitSequenceNumber, *transactionSPtr, applyContext, metadataCSPtr.RawPtr(), redoSPtr.RawPtr());
      }

      void CopyCheckpointToSecondary(/* [in] */ Data::TStore::Store<TKey, TValue> & secondaryStore)
      {
          // Get the current state from the Primary
          auto copyState = Store->GetCurrentState();

          // Start copying the state to the Secondary
          SyncAwait(secondaryStore.BeginSettingCurrentStateAsync());

          // Copy all state to the Secondary
          std::int64_t stateRecordNumber = 0;
          while (true)
          {
              OperationData::CSPtr operationData;
              SyncAwait(copyState->GetNextAsync(ktl::CancellationToken::None, operationData));
              if (operationData == nullptr)
              {
                  copyState->Dispose();
                  break; // Done with copy
              }

              SyncAwait(secondaryStore.SetCurrentStateAsync(stateRecordNumber, *operationData, ktl::CancellationToken::None));
              stateRecordNumber++;
          }

          SyncAwait(secondaryStore.EndSettingCurrentStateAsync(ktl::CancellationToken::None));
      }

      ktl::Awaitable<void> FullCopyToSecondaryAsync(/* [in] */ Data::TStore::Store<TKey, TValue> & secondaryStore)
      {
          // Checkpoint the Primary, to get all current state
          co_await CheckpointAsync(*Store);
          co_await CopyCheckpointToSecondaryAsync(secondaryStore);
          co_return;
      }
        
      ktl::Awaitable<void> CopyCheckpointToSecondaryAsync(/* [in] */ Data::TStore::Store<TKey, TValue> & secondaryStore)
      {
          // Get the current state from the Primary
          auto copyState = Store->GetCurrentState();

          // Start copying the state to the Secondary
          co_await secondaryStore.BeginSettingCurrentStateAsync();

          // Copy all state to the Secondary
          std::int64_t stateRecordNumber = 0;
          while (true)
          {
              OperationData::CSPtr operationData;
              co_await copyState->GetNextAsync(ktl::CancellationToken::None, operationData);
              if (operationData == nullptr)
              {
                  copyState->Dispose();
                  break; // Done with copy
              }

              co_await secondaryStore.SetCurrentStateAsync(stateRecordNumber, *operationData, ktl::CancellationToken::None);
              stateRecordNumber++;
          }

          co_await secondaryStore.EndSettingCurrentStateAsync(ktl::CancellationToken::None);
          co_return;
      }

      void Checkpoint(/* [in] */ bool waitForConsolidation = true)
      {
          SyncAwait(CheckpointAsync(waitForConsolidation));
      }

      std::int64_t Checkpoint(/* [in] */ Data::TStore::Store<TKey, TValue> & store, /* [in] */ bool waitForConsolidation = true)
      {
          return SyncAwait(CheckpointAsync(store, waitForConsolidation));
      }

      ktl::Awaitable<void> CheckpointAsync(/* [in] */ bool waitForConsolidation = true)
      {
          for (std::uint32_t i = 0; i < storesSPtr_->Count(); i++)
          {
              co_await CheckpointAsync(*(*storesSPtr_)[i], waitForConsolidation);
          }
      }

      ktl::Awaitable<std::int64_t> CheckpointAsync(/* [in] */ Data::TStore::Store<TKey, TValue> & store, /* [in] */ bool waitForConsolidation = true)
      {
          std::int64_t checkpointLSN = Replicator->IncrementAndGetCommitSequenceNumber();
          co_await PerformCheckpointAsync(store, checkpointLSN);

          if (waitForConsolidation && store.EnableBackgroundConsolidation)
          {
              auto consolidationTcsSPtr = store.ConsolidationTcs;
              if (consolidationTcsSPtr != nullptr)
              {
                  co_await consolidationTcsSPtr->GetAwaitable();
              }

              checkpointLSN = Replicator->IncrementAndGetCommitSequenceNumber();
              co_await PerformCheckpointAsync(store, checkpointLSN);

              consolidationTcsSPtr = store.ConsolidationTcs;
              if (consolidationTcsSPtr != nullptr)
              {
                  co_await consolidationTcsSPtr->GetAwaitable();
              }
          }

          co_return checkpointLSN;
      }

      void PerformCheckpoint(
          /* [in] */ Data::TStore::Store<TKey, TValue>& store,
          /* [in] */ std::int64_t checkpointLSN)
      {
          SyncAwait(PerformCheckpointAsync(store, checkpointLSN));
      }

      ktl::Awaitable<void> PerformCheckpointAsync(
          /* [in] */ Data::TStore::Store<TKey, TValue>& store,
          /* [in] */ std::int64_t checkpointLSN)
      {
          bool acquired = false;
          if (Replicator->ShouldSynchronizePrepareAndApply)
          {
              acquired = co_await Replicator->PrepareApplyLockSPtr->AcquireWriteLockAsync(10'000);
          }

          store.PrepareCheckpoint(checkpointLSN);

          if (acquired)
          {
              Replicator->PrepareApplyLockSPtr->ReleaseWriteLock();
          }

          co_await store.PerformCheckpointAsync(ktl::CancellationToken::None);
          co_await store.CompleteCheckpointAsync(ktl::CancellationToken::None);
      }

        void StoresPrepareCheckpoint()
        {
            std::int64_t checkpointLSN = Replicator->IncrementAndGetCommitSequenceNumber();

            for (std::uint32_t i = 0; i < storesSPtr_->Count(); i++)
            {
                (*storesSPtr_)[i]->PrepareCheckpoint(checkpointLSN);
            }
        }

        void PerformCheckpointOnStores()
        {
            for (std::uint32_t i = 0; i < storesSPtr_->Count(); i++)
            {
                SyncAwait((*storesSPtr_)[i]->PerformCheckpointAsync(ktl::CancellationToken::None));
            }
        }

        ktl::Awaitable<void> PerformCheckpointOnStoresAsync()
        {
            for (std::uint32_t i = 0; i < storesSPtr_->Count(); i++)
            {
                co_await (*storesSPtr_)[i]->PerformCheckpointAsync(ktl::CancellationToken::None);
            }
            co_return;
        }

      void CompleteCheckpointOnStores()
      {
          for (std::uint32_t i = 0; i < storesSPtr_->Count(); i++)
          {
              SyncAwait((*storesSPtr_)[i]->CompleteCheckpointAsync(ktl::CancellationToken::None));
          }
      }

      ktl::Awaitable<void> CompleteCheckpointOnStoresAsync()
      {
          for (std::uint32_t i = 0; i < storesSPtr_->Count(); i++)
          {
              co_await (*storesSPtr_)[i]->CompleteCheckpointAsync(ktl::CancellationToken::None);
          }
          co_return;
      }

      KSharedPtr<Data::TStore::Store<TKey, TValue>> CloseAndReOpenSecondary(/* [in] */ Data::TStore::Store<TKey, TValue>& store)
      {
          KSharedPtr<Data::TStore::Store<TKey, TValue>> storeSPtr = &store;

          for (std::uint32_t i = 0; i < secondaryStoresSPtr_->Count(); i++)
          {
              if (storeSPtr == (*secondaryStoresSPtr_)[i])
              {                
                  secondaryStoresSPtr_->Remove(i);
                  break;
              }
          }

          for (std::uint32_t i = 0; i < storesSPtr_->Count(); i++)
          {
              if (storeSPtr == (*storesSPtr_)[i])
              {
                  storesSPtr_->Remove(i);
                  break;
              }
          }

          for (std::uint32_t i = 0; i < secondariesReplicatorSPtr_->Count(); i++)
          {
              if (storeSPtr->TransactionalReplicatorSPtr == (*secondariesReplicatorSPtr_)[i])
              {
                  secondariesReplicatorSPtr_->Remove(i);
                  break;
              }
          }

          SyncAwait(storeSPtr->CloseAsync(ktl::CancellationToken::None));
          return CreateSecondary(storeSPtr->Name, storeSPtr->StateProviderId, *storeSPtr->WorkingDirectoryCSPtr, nullptr, nullptr);
      }

      ktl::Awaitable<KSharedPtr<Data::TStore::Store<TKey, TValue>>> CloseAndReOpenSecondaryAsync(/* [in] */ Data::TStore::Store<TKey, TValue>& store)
      {
          KSharedPtr<Data::TStore::Store<TKey, TValue>> storeSPtr = &store;

          for (std::uint32_t i = 0; i < secondaryStoresSPtr_->Count(); i++)
          {
              if (storeSPtr == (*secondaryStoresSPtr_)[i])
              {
                  secondaryStoresSPtr_->Remove(i);
                  break;
              }
          }

          for (std::uint32_t i = 0; i < storesSPtr_->Count(); i++)
          {
              if (storeSPtr == (*storesSPtr_)[i])
              {
                  storesSPtr_->Remove(i);
                  break;
              }
          }

          for (std::uint32_t i = 0; i < secondariesReplicatorSPtr_->Count(); i++)
          {
              if (storeSPtr->TransactionalReplicatorSPtr == (*secondariesReplicatorSPtr_)[i])
              {
                  secondariesReplicatorSPtr_->Remove(i);
                  break;
              }
          }

          co_await storeSPtr->CloseAsync(ktl::CancellationToken::None);
          co_return co_await CreateSecondaryAsync(storeSPtr->Name, storeSPtr->StateProviderId, *storeSPtr->WorkingDirectoryCSPtr, nullptr, nullptr);
      }

        void RemoveStateAndReopenStore()
        {
            auto currentFolderPath = storeSPtr_->WorkingDirectoryCSPtr;
            SyncAwait(mockReplicatorSPtr_->RemoveStateAndCloseAsync());
            if (!Common::Directory::Exists(currentFolderPath->operator wchar_t const *()))
            {
                Common::ErrorCode errorCode = Common::Directory::Create2(currentFolderPath->operator wchar_t const *());
                if (errorCode.IsSuccess() == false)
                {
                    throw ktl::Exception(errorCode.ToHResult());
                }
            }

            KUriView name(L"fabric:/Store");

            KWeakRef<ITransactionalReplicator>::SPtr tmpWRef;
            ktl::StatusCode status = mockReplicatorSPtr_->ITransactionalReplicator::GetWeakIfRef(tmpWRef);
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));
            storeSPtr_ = CreateStore(*tmpWRef, name, 5, *currentFolderPath, nullptr, nullptr);
            IStateProvider2::SPtr stateProviderSPtr(storeSPtr_.RawPtr());
            mockReplicatorSPtr_->RegisterStateProvider(storeSPtr_->Name, *stateProviderSPtr);
            SyncAwait(Store->OpenAsync(ktl::CancellationToken::None));
            SyncAwait(Store->ChangeRoleAsync(FABRIC_REPLICA_ROLE_PRIMARY, ktl::CancellationToken::None));

            (*storesSPtr_)[0] = storeSPtr_; // Replace the old closed primary store with the new one
        }

        ktl::Awaitable<void> RemoveStateAndReopenStoreAsync()
        {
            auto currentFolderPath = storeSPtr_->WorkingDirectoryCSPtr;
            co_await mockReplicatorSPtr_->RemoveStateAndCloseAsync();
            if (!Common::Directory::Exists(currentFolderPath->operator wchar_t const *()))
            {
                Common::ErrorCode errorCode = Common::Directory::Create2(currentFolderPath->operator wchar_t const *());
                if (errorCode.IsSuccess() == false)
                {
                    throw ktl::Exception(errorCode.ToHResult());
                }
            }

            KUriView name(L"fabric:/Store");

            KWeakRef<ITransactionalReplicator>::SPtr tmpWRef;
            ktl::StatusCode status = mockReplicatorSPtr_->ITransactionalReplicator::GetWeakIfRef(tmpWRef);
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));
            storeSPtr_ = CreateStore(*tmpWRef, name, 5, *currentFolderPath, nullptr, nullptr);
            IStateProvider2::SPtr stateProviderSPtr(storeSPtr_.RawPtr());
            mockReplicatorSPtr_->RegisterStateProvider(storeSPtr_->Name, *stateProviderSPtr);
            co_await Store->OpenAsync(ktl::CancellationToken::None);
            co_await Store->ChangeRoleAsync(FABRIC_REPLICA_ROLE_PRIMARY, ktl::CancellationToken::None);

            (*storesSPtr_)[0] = storeSPtr_; // Replace the old closed primary store with the new one

            co_return;
        }

        std::int64_t CloseAndReOpenStore(KSharedPtr<IDictionaryChangeHandler<TKey, TValue>> changeHandlerSPtr, DictionaryChangeEventMask::Enum mask = DictionaryChangeEventMask::Enum::All)
        {
            KArray<KString::CSPtr> workingFolders(this->GetAllocator());

            bool snappedShouldLoadValuesOnRecovery = storeSPtr_->ShouldLoadValuesOnRecovery;

            auto snappedReplicaCount = storesSPtr_->Count();
            // Close
            for (std::uint32_t i = 0; i < storesSPtr_->Count(); i++)
            {
                auto store = (*storesSPtr_)[i];
                workingFolders.Append(store->WorkingDirectoryCSPtr);
                SyncAwait(store->CloseAsync(ktl::CancellationToken::None));
            }

            storeSPtr_ = nullptr;
            secondaryStoresSPtr_->Clear();
            storesSPtr_->Clear();
            secondariesReplicatorSPtr_->Clear();
            mockReplicatorSPtr_->ClearSecondary();

            KUriView name(L"fabric:/Store");

            KWeakRef<ITransactionalReplicator>::SPtr tmpWRef;
            ktl::StatusCode status = mockReplicatorSPtr_->ITransactionalReplicator::GetWeakIfRef(tmpWRef);
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));

            // Instantiate primary      
            storeSPtr_ = CreateStore(*tmpWRef, name, 5, *workingFolders[0], nullptr, nullptr);
            storeSPtr_->DictionaryChangeHandlerSPtr = changeHandlerSPtr;
            storeSPtr_->DictionaryChangeHandlerMask = mask;
            storeSPtr_->ShouldLoadValuesOnRecovery = snappedShouldLoadValuesOnRecovery;

            IStateProvider2::SPtr stateProviderSPtr(storeSPtr_.RawPtr());
            mockReplicatorSPtr_->RegisterStateProvider(storeSPtr_->Name, *stateProviderSPtr);
            storesSPtr_->Append(storeSPtr_);

            // Time recovery
            Common::Stopwatch stopwatch;
            stopwatch.Start();
            SyncAwait(mockReplicatorSPtr_->OpenAsync());
            stopwatch.Stop();

            std::int64_t recoveryTime = stopwatch.ElapsedMilliseconds;

            //create secondary replicator and stores.
            for (std::uint32_t i = 1; i < snappedReplicaCount; i++)
            {
                auto secondary = CreateSecondary(name, 5, *workingFolders[i], nullptr, nullptr, mockReplicatorSPtr_->HasPeristedState, FABRIC_REPLICA_ROLE_ACTIVE_SECONDARY, changeHandlerSPtr, mask);
            }

            mockReplicatorSPtr_->UpdateSecondaryLSN();

            return recoveryTime;
        }

        ktl::Awaitable<std::int64_t> CloseAndReOpenStoreAsync(KSharedPtr<IDictionaryChangeHandler<TKey, TValue>> changeHandlerSPtr, DictionaryChangeEventMask::Enum mask = DictionaryChangeEventMask::Enum::All)
        {
            KArray<KString::CSPtr> workingFolders(this->GetAllocator());

            bool snappedShouldLoadValuesOnRecovery = storeSPtr_->ShouldLoadValuesOnRecovery;

            auto snappedReplicaCount = storesSPtr_->Count();
            // Close
            for (std::uint32_t i = 0; i < storesSPtr_->Count(); i++)
            {
                auto store = (*storesSPtr_)[i];
                workingFolders.Append(store->WorkingDirectoryCSPtr);
                co_await store->CloseAsync(ktl::CancellationToken::None);
            }

            storeSPtr_ = nullptr;
            secondaryStoresSPtr_->Clear();
            storesSPtr_->Clear();
            secondariesReplicatorSPtr_->Clear();
            mockReplicatorSPtr_->ClearSecondary();

            KUriView name(L"fabric:/Store");

            KWeakRef<ITransactionalReplicator>::SPtr tmpWRef;
            ktl::StatusCode status = mockReplicatorSPtr_->ITransactionalReplicator::GetWeakIfRef(tmpWRef);
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));

            // Instantiate primary      
            storeSPtr_ = CreateStore(*tmpWRef, name, 5, *workingFolders[0], nullptr, nullptr);
            storeSPtr_->DictionaryChangeHandlerSPtr = changeHandlerSPtr;
            storeSPtr_->DictionaryChangeHandlerMask = mask;
            storeSPtr_->ShouldLoadValuesOnRecovery = snappedShouldLoadValuesOnRecovery;

            IStateProvider2::SPtr stateProviderSPtr(storeSPtr_.RawPtr());
            mockReplicatorSPtr_->RegisterStateProvider(storeSPtr_->Name, *stateProviderSPtr);
            storesSPtr_->Append(storeSPtr_);

            // Time recovery
            Common::Stopwatch stopwatch;
            stopwatch.Start();
            co_await mockReplicatorSPtr_->OpenAsync();
            stopwatch.Stop();

            std::int64_t recoveryTime = stopwatch.ElapsedMilliseconds;

            //create secondary replicator and stores.
            for (std::uint32_t i = 1; i < snappedReplicaCount; i++)
            {
                auto secondary = co_await CreateSecondaryAsync(name, 5, *workingFolders[i], nullptr, nullptr, mockReplicatorSPtr_->HasPeristedState, FABRIC_REPLICA_ROLE_ACTIVE_SECONDARY, changeHandlerSPtr, mask);
            }

            mockReplicatorSPtr_->UpdateSecondaryLSN();

            co_return recoveryTime;
        }

        std::int64_t CloseAndReOpenStore()
        {
           return CloseAndReOpenStore(nullptr);
        }

        ktl::Awaitable<std::int64_t> CloseAndReOpenStoreAsync()
        {
            return CloseAndReOpenStoreAsync(nullptr);
        }

        KSharedPtr<Data::TStore::Store<TKey, TValue>> CreateStore(
            /* [in] */ KWeakRef<TxnReplicator::ITransactionalReplicator> & transactionalReplicatorWRef,
            /* [in] */ KUriView const & name,
            /* [in] */ std::int64_t stateProviderId,
            /* [in] */ KStringView const & workFolder,
            /* [in][optional] */ OperationData const * const initializationContext,
            /* [in][optional] */ KSharedArray<TxnReplicator::IStateProvider2::SPtr> const * const children)
        {
            (void)initializationContext;

            KAllocator& allocator = GetAllocator();

            KSharedPtr<TKeyComparer> comparerSPtr = nullptr;
            ktl::StatusCode status = TKeyComparer::Create(GetAllocator(), comparerSPtr);
            Diagnostics::Validate(status);

            typename TKeySerializer::SPtr keyStateSerializer = nullptr;
            typename TValueSerializer::SPtr valueStateSerializer = nullptr;

            status = TKeySerializer::Create(allocator, keyStateSerializer);
            Diagnostics::Validate(status);
            status = TValueSerializer::Create(allocator, valueStateSerializer);
            Diagnostics::Validate(status);

            typename Data::TStore::Store<TKey, TValue>::SPtr storeSPtr = nullptr;

            KUriView nameCast = const_cast<KUriView &>(name);
            status = Data::TStore::Store<TKey, TValue>::Create(
                *GetPartitionedReplicaId(), 
                *comparerSPtr, 
                hashFunction_, 
                allocator, 
                nameCast, 
                stateProviderId,
                *keyStateSerializer, 
                *valueStateSerializer, 
                storeSPtr);
            CODING_ERROR_ASSERT(status == STATUS_SUCCESS);

            storeSPtr->Initialize(transactionalReplicatorWRef, workFolder, children);

            return storeSPtr;
        }

        KSharedPtr<Data::TStore::Store<TKey, TValue>> CreateSecondary(
            /* [in] */ KUriView const & name,
            /* [in] */ std::int64_t stateProviderId,
            /* [in] */ KStringView const & workFolder,
            /* [in][optional] */ OperationData const * const initializationContext,
            /* [in][optional] */ KSharedArray<TxnReplicator::IStateProvider2::SPtr> const * const children,
            /* [in] */ bool hasPersistedState = true,
            /* [in] */ FABRIC_REPLICA_ROLE role = FABRIC_REPLICA_ROLE_ACTIVE_SECONDARY,
            /* [in][optional] */ KSharedPtr<IDictionaryChangeHandler<TKey, TValue>> changeHandlerSPtr = nullptr,
            /* [in][optional] */ DictionaryChangeEventMask::Enum mask = DictionaryChangeEventMask::Enum::All)
        {
            //create secondary replicator.
            auto secondaryReplicator = CreateMockReplicator(role, hasPersistedState);
            secondaryReplicator->SetReadable(true);
            secondariesReplicatorSPtr_->Append(secondaryReplicator);

            KWeakRef<ITransactionalReplicator>::SPtr tmpWRef;
            ktl::StatusCode status = secondaryReplicator->ITransactionalReplicator::GetWeakIfRef(tmpWRef);
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));

            //create secondary store.
            auto secondaryStoreSPtr = CreateStore(*tmpWRef, name, stateProviderId, workFolder, initializationContext, children);
            secondaryStoreSPtr->DictionaryChangeHandlerSPtr = changeHandlerSPtr;
            secondaryStoreSPtr->DictionaryChangeHandlerMask = mask;
            secondaryStoresSPtr_->Append(secondaryStoreSPtr);
            storesSPtr_->Append(secondaryStoreSPtr);

            //add the secondary store.
            IStateProvider2::SPtr stateProviderSPtr(secondaryStoreSPtr.RawPtr());
            secondaryReplicator->RegisterStateProvider(secondaryStoreSPtr->Name, *stateProviderSPtr);

            //register the secondary replicator.
            mockReplicatorSPtr_->RegisterSecondary(*secondaryReplicator);

            //open secondary replicator.
            SyncAwait(secondaryReplicator->OpenAsync());

            return secondaryStoreSPtr;
        }

        ktl::Awaitable<KSharedPtr<Data::TStore::Store<TKey, TValue>>> CreateSecondaryAsync(
            /* [in] */ KUriView const & name,
            /* [in] */ std::int64_t stateProviderId,
            /* [in] */ KStringView const & workFolder,
            /* [in][optional] */ OperationData const * const initializationContext,
            /* [in][optional] */ KSharedArray<TxnReplicator::IStateProvider2::SPtr> const * const children,
            /* [in] */ bool hasPersistedState = true,
            /* [in] */ FABRIC_REPLICA_ROLE role = FABRIC_REPLICA_ROLE_ACTIVE_SECONDARY,
            /* [in][optional] */ KSharedPtr<IDictionaryChangeHandler<TKey, TValue>> changeHandlerSPtr = nullptr,
            /* [in][optional] */ DictionaryChangeEventMask::Enum mask = DictionaryChangeEventMask::Enum::All)
        {
            //create secondary replicator.
            auto secondaryReplicator = CreateMockReplicator(role, hasPersistedState);
            secondaryReplicator->SetReadable(true);
            secondariesReplicatorSPtr_->Append(secondaryReplicator);

            KWeakRef<ITransactionalReplicator>::SPtr tmpWRef;
            ktl::StatusCode status = secondaryReplicator->ITransactionalReplicator::GetWeakIfRef(tmpWRef);
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));

            //create secondary store.
            auto secondaryStoreSPtr = CreateStore(*tmpWRef, name, stateProviderId, workFolder, initializationContext, children);
            secondaryStoreSPtr->DictionaryChangeHandlerSPtr = changeHandlerSPtr;
            secondaryStoreSPtr->DictionaryChangeHandlerMask = mask;
            secondaryStoresSPtr_->Append(secondaryStoreSPtr);
            storesSPtr_->Append(secondaryStoreSPtr);

            //add the secondary store.
            IStateProvider2::SPtr stateProviderSPtr(secondaryStoreSPtr.RawPtr());
            secondaryReplicator->RegisterStateProvider(secondaryStoreSPtr->Name, *stateProviderSPtr);

            //register the secondary replicator.
            mockReplicatorSPtr_->RegisterSecondary(*secondaryReplicator);

            //open secondary replicator.
            co_await secondaryReplicator->OpenAsync();

            co_return secondaryStoreSPtr;
        }

        KSharedPtr<Data::TStore::Store<TKey, TValue>> CreateSecondary()
        {
            bool hasPersistedState = mockReplicatorSPtr_->HasPeristedState;
            KString::CSPtr workFolder = hasPersistedState ? CreateTempDirectory() : Store->WorkingDirectoryCSPtr;
            return CreateSecondary(Store->Name, storeSPtr_->StateProviderId, *workFolder, nullptr, nullptr, hasPersistedState);
        }

        ktl::Awaitable<KSharedPtr<Data::TStore::Store<TKey, TValue>>> CreateSecondaryAsync()
        {
            bool hasPersistedState = mockReplicatorSPtr_->HasPeristedState;
            KString::CSPtr workFolder = hasPersistedState ? CreateTempDirectory() : Store->WorkingDirectoryCSPtr;
            co_return co_await CreateSecondaryAsync(Store->Name, storeSPtr_->StateProviderId, *workFolder, nullptr, nullptr, hasPersistedState);
        }

        KSharedPtr<Data::TStore::Store<TKey, TValue>> CloseAndRecoverSecondary(
            /* [in] */ Data::TStore::Store<TKey, TValue> & secondaryStore,
            /* [in] */ MockTransactionalReplicator & secondaryReplicator)
        {
            KSharedPtr<Data::TStore::Store<TKey, TValue>> storeSPtr = &secondaryStore;
            MockTransactionalReplicator::SPtr replicatorSPtr = &secondaryReplicator;

            auto currentFolderPath = secondaryStore.WorkingDirectoryCSPtr;

            SyncAwait(storeSPtr->CloseAsync(ktl::CancellationToken::None));
            TxnReplicator::Transaction::SPtr transactionSPtr = CreateReplicatorTransaction();
            SyncAwait(replicatorSPtr->RemoveAsync(*transactionSPtr, storeSPtr->Name, DefaultTimeout, ktl::CancellationToken::None));

            KWeakRef<ITransactionalReplicator>::SPtr tmpWRef;
            auto status = replicatorSPtr->ITransactionalReplicator::GetWeakIfRef(tmpWRef);
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));

            auto newSecondarySPtr = CreateStore(*tmpWRef, storeSPtr->Name, 5, *currentFolderPath, nullptr, nullptr);
            replicatorSPtr->RegisterStateProvider(newSecondarySPtr->Name, *newSecondarySPtr);

            SyncAwait(newSecondarySPtr->OpenAsync(ktl::CancellationToken::None));
            SyncAwait(newSecondarySPtr->RecoverCheckpointAsync(ktl::CancellationToken::None));
            SyncAwait(newSecondarySPtr->ChangeRoleAsync(FABRIC_REPLICA_ROLE_IDLE_SECONDARY, ktl::CancellationToken::None));
            SyncAwait(newSecondarySPtr->ChangeRoleAsync(FABRIC_REPLICA_ROLE_ACTIVE_SECONDARY, ktl::CancellationToken::None));

            return newSecondarySPtr;
        }

        ktl::Awaitable<KSharedPtr<Data::TStore::Store<TKey, TValue>>> CloseAndRecoverSecondaryAsync(
            /* [in] */ Data::TStore::Store<TKey, TValue> & secondaryStore,
            /* [in] */ MockTransactionalReplicator & secondaryReplicator)
        {
            KSharedPtr<Data::TStore::Store<TKey, TValue>> storeSPtr = &secondaryStore;
            MockTransactionalReplicator::SPtr replicatorSPtr = &secondaryReplicator;

            auto currentFolderPath = secondaryStore.WorkingDirectoryCSPtr;

            co_await storeSPtr->CloseAsync(ktl::CancellationToken::None);
            TxnReplicator::Transaction::SPtr transactionSPtr = CreateReplicatorTransaction();
            co_await replicatorSPtr->RemoveAsync(*transactionSPtr, storeSPtr->Name, DefaultTimeout, ktl::CancellationToken::None);

            KWeakRef<ITransactionalReplicator>::SPtr tmpWRef;
            auto status = replicatorSPtr->ITransactionalReplicator::GetWeakIfRef(tmpWRef);
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));

            auto newSecondarySPtr = CreateStore(*tmpWRef, storeSPtr->Name, 5, *currentFolderPath, nullptr, nullptr);
            replicatorSPtr->RegisterStateProvider(newSecondarySPtr->Name, *newSecondarySPtr);

            co_await newSecondarySPtr->OpenAsync(ktl::CancellationToken::None);
            co_await newSecondarySPtr->RecoverCheckpointAsync(ktl::CancellationToken::None);
            co_await newSecondarySPtr->ChangeRoleAsync(FABRIC_REPLICA_ROLE_IDLE_SECONDARY, ktl::CancellationToken::None);
            co_await newSecondarySPtr->ChangeRoleAsync(FABRIC_REPLICA_ROLE_ACTIVE_SECONDARY, ktl::CancellationToken::None);

            co_return newSecondarySPtr;
        }

        KSharedPtr<StoreTransaction<TKey, TValue>> CreateTransaction()
        {
            KAllocator& allocator = GetAllocator();
            auto transactionId = ++transactionId_;
            typename StoreTransaction<TKey, TValue>::SPtr storeTxn = nullptr;

            // todo: once store id is generated, remove this workaround.
            std::int64_t storeId = 1;
            ktl::StatusCode status = StoreTransaction<TKey, TValue>::Create(
                transactionId, 
                storeId, 
                *storeSPtr_->KeyComparerSPtr, 
                *Store->TraceComponent,
                allocator, 
                storeTxn);
            CODING_ERROR_ASSERT(status == STATUS_SUCCESS);
            return storeTxn;
        }

        KSharedPtr<TxnReplicator::Transaction> CreateReplicatorTransaction(/* [in] */ Data::TStore::Store<TKey, TValue>& store)
        {
            CODING_ERROR_ASSERT(store.TransactionalReplicatorSPtr);
            return Transaction::CreateTransaction(*store.TransactionalReplicatorSPtr, GetAllocator());
        }


        KSharedPtr<TxnReplicator::Transaction> CreateReplicatorTransaction()
        {
            return Transaction::CreateTransaction(*mockReplicatorSPtr_, GetAllocator());
        }

        __declspec(noinline) // Necessary to work around issue in compiler retail builds
        KSharedPtr<WriteTransaction<TKey, TValue>> CreateWriteTransaction()
        {
            return CreateWriteTransaction(*storeSPtr_);
        }

        __declspec(noinline) // Necessary to work around issue in compiler retail builds
        KSharedPtr<WriteTransaction<TKey, TValue>> CreateWriteTransaction(/* [in] */ Data::TStore::Store<TKey, TValue>& store)
        {
            Transaction::SPtr tx = CreateReplicatorTransaction(store);
            KSharedPtr<StoreTransaction<TKey, TValue>> storeTransaction = store.CreateStoreTransaction(*tx);

            KSharedPtr<WriteTransaction<TKey, TValue>> writeTransactionSPtr = nullptr;
            ktl::StatusCode status = WriteTransaction<TKey, TValue>::Create(store, *tx, *storeTransaction, GetAllocator(), writeTransactionSPtr);
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));
            return writeTransactionSPtr;
        }

        PartitionedReplicaId::SPtr GetPartitionedReplicaId()
        {
            KAllocator& allocator = GetAllocator();
            KGuid guid;
            guid.CreateNew();
            ::FABRIC_REPLICA_ID replicaId = 1;
            return PartitionedReplicaId::Create(guid, replicaId, allocator);
        }

        void VerifyCount(/* [in] */ std::int64_t expectedCount = -1)
        {
            VerifyCount(*Store, expectedCount);
        }

        void VerifyCount(/* [in] */ Data::TStore::Store<TKey, TValue> & store, /* [in] */ std::int64_t expectedCount = -1)
        {
            auto actualCount = store.Count;
            CODING_ERROR_ASSERT(expectedCount >= -1);
            CODING_ERROR_ASSERT(actualCount >= 0);

            if (expectedCount != -1)
            {
                CODING_ERROR_ASSERT(actualCount == expectedCount);
            }
        }

        void VerifyCountInAllStores(/* [in] */ std::int64_t expectedCount = -1)
        {
            for (std::uint32_t i = 0; i < storesSPtr_->Count(); i++)
            {
                VerifyCount(*(*storesSPtr_)[i], expectedCount);
            }
        }

        Awaitable<void> VerifyKeyExistsAsync(
            /* [in] */ Data::TStore::Store<TKey, TValue>& store,
            /* [in] */ StoreTransaction<TKey, TValue>& tx,
            /* [in] */ TKey key,
            /* [in] */ TValue defaultValue,
            /* [in] */ TValue expectedValue,
            /* [in] */ ValueEqualityFunctionType equalityFunction = DefaultEqualityFunction)
        {
            KSharedPtr<Data::TStore::Store<TKey, TValue>> storeSPtr = &store;
            KSharedPtr<StoreTransaction<TKey, TValue>> txSPtr = &tx;
            
            bool exists = co_await storeSPtr->ContainsKeyAsync(*txSPtr, key, DefaultTimeout, ktl::CancellationToken::None);
            CODING_ERROR_ASSERT(exists);
                
            KeyValuePair<std::int64_t, TValue> kvpair(-1, defaultValue);
            bool result = co_await storeSPtr->ConditionalGetAsync(*txSPtr, key, DefaultTimeout, kvpair, ktl::CancellationToken::None);
            CODING_ERROR_ASSERT(result);
            TValue value = kvpair.Value;
            CODING_ERROR_ASSERT(equalityFunction(expectedValue, value));
            co_return;
        }

        Awaitable<void> VerifyKeyExistsAsync(
            /* [in] */ Data::TStore::Store<TKey, TValue>& store,
            /* [in] */ TKey key,
            /* [in] */ TValue defaultValue,
            /* [in] */ TValue expectedValue,
            /* [in] */ ValueEqualityFunctionType equalityFunction = DefaultEqualityFunction)
        {
            KSharedPtr<Data::TStore::Store<TKey, TValue>> storeSPtr = &store;

            KeyValuePair<std::int64_t, TValue> kvpair(-1, defaultValue);

            // Repeatable read
            KSharedPtr<StoreTransaction<TKey, TValue>> storeTxn1SPtr = CreateTransaction();
            storeTxn1SPtr->ReadIsolationLevel = StoreTransactionReadIsolationLevel::Enum::ReadRepeatable;
            bool exists = co_await storeSPtr->ContainsKeyAsync(*storeTxn1SPtr, key, DefaultTimeout, ktl::CancellationToken::None);
            CODING_ERROR_ASSERT(exists);
            bool result = co_await storeSPtr->ConditionalGetAsync(*storeTxn1SPtr, key, DefaultTimeout, kvpair, ktl::CancellationToken::None);
            CODING_ERROR_ASSERT(result);
            TValue value = kvpair.Value;
            CODING_ERROR_ASSERT(equalityFunction(expectedValue, value));

            storeTxn1SPtr->Unlock();

            // Read committed
            //KSharedPtr<StoreTransaction<TKey, TValue>> storeTxn2SPtr = CreateTransaction();
            //storeTxn2SPtr->ReadIsolationLevel = StoreTransactionReadIsolationLevel::Enum::ReadCommitted;
            //result = co_await store.ConditionalGetAsync(*storeTxn2SPtr, key, DefaultTimeout, kvpair, ktl::CancellationToken::None);
            //CODING_ERROR_ASSERT(result);
            //value = kvpair.Value;
            //CODING_ERROR_ASSERT(equalityFunction(expectedValue, value));
            //storeTxn2SPtr->Unlock();
            co_return;
        }

        Awaitable<void> VerifyKeyExistsInStoresAsync(
            /* [in] */ TKey key,
            /* [in] */ TValue defaultValue,
            /* [in] */ TValue expectedValue,
            /* [in] */ ValueEqualityFunctionType equalityFunction = DefaultEqualityFunction)
        {
            for (std::uint32_t i = 0; i < storesSPtr_->Count(); i++)
            {
                co_await VerifyKeyExistsAsync(*(*storesSPtr_)[i], key, defaultValue, expectedValue, equalityFunction);
            }
        }

        Awaitable<void> VerifyKeyDoesNotExistAsync(
            /* [in] */ Data::TStore::Store<TKey, TValue>& store,
            /* [in] */ StoreTransaction<TKey, TValue>& tx,
            /* [in] */ TKey key)
        {
            KSharedPtr<Data::TStore::Store<TKey, TValue>> storeSPtr = &store;
            KSharedPtr<StoreTransaction<TKey, TValue>> txSPtr = &tx;

            bool exists = co_await storeSPtr->ContainsKeyAsync(*txSPtr, key, DefaultTimeout, ktl::CancellationToken::None);
            CODING_ERROR_ASSERT(exists == false);
            
            KeyValuePair<std::int64_t, TValue> kvpair;
            bool result = co_await storeSPtr->ConditionalGetAsync(*txSPtr, key, DefaultTimeout, kvpair, ktl::CancellationToken::None);
            CODING_ERROR_ASSERT(result == false);
            co_return;
        }

        Awaitable<void> VerifyKeyDoesNotExistAsync(
            /* [in] */ Data::TStore::Store<TKey, TValue>& store,
            /* [in] */ TKey key)
        {
            KSharedPtr<Data::TStore::Store<TKey, TValue>> storeSPtr = &store;

            KeyValuePair<std::int64_t, TValue> kvpair;

            // Repeatable read
            KSharedPtr<StoreTransaction<TKey, TValue>> storeTxn1SPtr = CreateTransaction();
            storeTxn1SPtr->ReadIsolationLevel = StoreTransactionReadIsolationLevel::Enum::ReadRepeatable;
            bool exists = co_await storeSPtr->ContainsKeyAsync(*storeTxn1SPtr, key, DefaultTimeout, ktl::CancellationToken::None);
            CODING_ERROR_ASSERT(exists == false);
            bool result = co_await storeSPtr->ConditionalGetAsync(*storeTxn1SPtr, key, DefaultTimeout, kvpair, ktl::CancellationToken::None);
            CODING_ERROR_ASSERT(result == false);
            storeTxn1SPtr->Unlock();

            // Read committed
            //KSharedPtr<StoreTransaction<TKey, TValue>> storeTxn2SPtr = CreateTransaction();
            //storeTxn2SPtr->ReadIsolationLevel = StoreTransactionReadIsolationLevel::Enum::ReadCommitted;
            //result = co_await store.ConditionalGetAsync(*storeTxn2SPtr, key, DefaultTimeout, kvpair, ktl::CancellationToken::None);
            //CODING_ERROR_ASSERT(result == false);
            //storeTxn2SPtr->Unlock();
            co_return;
        }

        Awaitable<void> VerifyKeyDoesNotExistInStoresAsync(/* [in] */ TKey key)
        {
            for (std::uint32_t i = 0; i < storesSPtr_->Count(); i++)
            {
                co_await VerifyKeyDoesNotExistAsync(*(*storesSPtr_)[i], key);
            }
        }

        Awaitable<void> TraceMemoryUsagePeriodically(
            /* [in] */ Common::TimeSpan period,
            /* [in] */ bool useMegabytes,
            /* [in] */ CancellationToken cancellationToken)
        {
            co_await CorHelper::ThreadPoolThread(GetAllocator().GetKtlSystem().DefaultThreadPool());
            while (!cancellationToken.IsCancellationRequested)
            {
                std::int64_t processMemory = Diagnostics::GetProcessMemoryUsageBytes();
                std::int64_t bufferSize = -1;

                KSharedPtr<ConsolidationManager<TKey, TValue>> consolidationManagerSPtr = this->Store->ConsolidationManagerSPtr;
                if (consolidationManagerSPtr != nullptr)
                { 
                    bufferSize = Store->GetMemorySize();
                }

                if (useMegabytes)
                {
                    Trace.WriteInfo("Memory", "Count={0} keys; Process Memory={1} MB; Buffer Size={2} MB", Store->Count, processMemory >> 20, bufferSize >> 20);
                }
                else
                {
                    Trace.WriteInfo("Memory", "Count={0} keys; Process Memory={1} KB; Buffer Size={2} KB", Store->Count, processMemory >> 10, bufferSize >> 10);
                }

                co_await KTimer::StartTimerAsync(GetAllocator(), STORETESTBASE_TAG, static_cast<std::uint32_t>(period.TotalMilliseconds()), nullptr);
            }
        }

        KSharedPtr<MockTransactionalReplicator> CreateMockReplicator(/* [in] */ FABRIC_REPLICA_ROLE role, /* [in] */ bool hasPersistedState) //TODO: IStatefulServicePartition& partition
        {
            KAllocator& allocator = GetAllocator();
            MockTransactionalReplicator::SPtr replicator = nullptr;
            ktl::StatusCode status = MockTransactionalReplicator::Create(allocator, hasPersistedState, replicator);
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));
            replicator->Initialize(*GetPartitionedReplicaId());
            replicator->Role = role;
            return replicator;
        }

        KString::SPtr CreateGuidString()
        {
            KGuid guid;
            guid.CreateNew();
            KString::SPtr stringSPtr = nullptr;
            ktl::StatusCode status = KString::Create(stringSPtr, GetAllocator(), KStringView::MaxGuidString);
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));
            bool result = stringSPtr->FromGUID(guid);
            CODING_ERROR_ASSERT(result);

            return stringSPtr;
        }

        KString::CSPtr CreateFileString(/* [in] */ KStringView const & name)
        {
            KString::SPtr fileName;
            KAllocator& allocator = GetAllocator();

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

        KString::CSPtr CreateTempDirectory()
        {
            // TODO: Create directories based on partition and replica ID
            KString::SPtr fileName = CreateGuidString();
            KString::CSPtr currentFolderPath = CreateFileString(*fileName);
            Common::ErrorCode errorCode = Common::Directory::Create2(currentFolderPath->operator wchar_t const *());
            if (errorCode.IsSuccess() == false)
            {
                throw ktl::Exception(errorCode.ToHResult());
            }
            return currentFolderPath;
        }

        KAllocator& GetAllocator()
        {
            return ktlSystem_->NonPagedAllocator();
        }

        static bool DefaultEqualityFunction(TValue & one, TValue & two)
        {
            return one == two;
        }

        template <typename KeyType>
        static std::uint32_t DefaultHash(/* [in] */ KeyType const & key)
        {
            return K_DefaultHashFunction(key);
        }

        template <>
        static std::uint32_t DefaultHash(/* [in] */ int const & key)
        {
            return K_DefaultHashFunction(std::int64_t(key));
        }

        template <>
        static std::uint32_t DefaultHash(/* [in] */ KBuffer::SPtr const & key)
        {
            return KBufferComparer::Hash(key);
        }


    private:

        KSharedArray<MockTransactionalReplicator::SPtr>::SPtr secondariesReplicatorSPtr_ = nullptr;
        KSharedPtr<MockTransactionalReplicator> mockReplicatorSPtr_ = nullptr;
        KSharedPtr<Data::TStore::Store<TKey, TValue>> storeSPtr_ = nullptr;
        KSharedPtr<KSharedArray<KSharedPtr<Data::TStore::Store<TKey, TValue>>>> secondaryStoresSPtr_ = nullptr;
        KSharedPtr<KSharedArray<KSharedPtr<Data::TStore::Store<TKey, TValue>>>> storesSPtr_ = nullptr;
        KtlSystem* ktlSystem_;
        bool ktlInitialized_ = false;
        std::atomic<std::int64_t> transactionId_ = 0;
        KDelegate<std::uint32_t(const TKey & Key)> hashFunction_;
    };
}

