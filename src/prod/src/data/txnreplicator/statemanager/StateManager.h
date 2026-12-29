// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>
#include <shared_mutex>

#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace Data
{
    namespace StateManager
    {
        //
        // Manages State Providers.
        //
        class StateManager final : 
            public KAsyncServiceBase, 
            public KWeakRefType<StateManager>,
            public IStateManager,
            public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::SM>
        {
            friend class StateManagerTests::RecoveryTest;

            K_FORCE_SHARED(StateManager)

            K_SHARED_INTERFACE_IMP(IStateManager)
            K_SHARED_INTERFACE_IMP(IStateProviderMap)
            K_SHARED_INTERFACE_IMP(ITransactionStateManager)
            K_SHARED_INTERFACE_IMP(IStateProviderManager)

            K_WEAKREF_INTERFACE_IMP(IStateManager, StateManager)
            K_WEAKREF_INTERFACE_IMP(ITransactionStateManager, StateManager)
            K_WEAKREF_INTERFACE_IMP(IStateProviderManager, StateManager)

        public: // Static consts.
            static constexpr std::int64_t StateManagerId = Constants::StateManagerId;
            static inline KUriView const & StateManagerName = Constants::StateManagerName;

        public: // Life cycle
            static ktl::StatusCode Create(
                Utilities::PartitionedReplicaId const & traceId,
                TxnReplicator::IRuntimeFolders & runtimeFolders,
                Data::Utilities::IStatefulPartition & partition,
                IStateProvider2Factory & stateProviderFactory,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                bool hasPersistedState,
                KAllocator& allocator,
                SPtr & result) noexcept;

            void Initialize(
                TxnReplicator::ITransactionalReplicator & transactionalReplicator,
                TxnReplicator::ILoggingReplicator & loggingReplicator) override;

            ktl::Awaitable<ktl::StatusCode> OpenAsync(
                bool completeCheckpoint,
                bool cleanupRestore,
                ktl::CancellationToken & cancellationToken) noexcept override;

            ktl::Awaitable<void> ChangeRoleAsync(
                FABRIC_REPLICA_ROLE newRole,
                ktl::CancellationToken & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> CloseAsync(
                ktl::CancellationToken & cancellationToken) noexcept override;

        public: // Notification APIs
            ktl::StatusCode RegisterStateManagerChangeHandler(
                TxnReplicator::IStateManagerChangeHandler & stateManagerChangeHandler) noexcept override;

            ktl::StatusCode UnRegisterStateManagerChangeHandler() noexcept override;

        public: // IStateProviderMap APIs
            /// <summary>
            /// Gets the given state provider registered with the state manager.
            /// </summary>
            // Error Code Info:
            //  Success:
            //      SF_STATUS_NAME_DOES_NOT_EXIST: Requested ISP2 does not exist, return nullptr
            //      STATUS_SUCCESS: Indicates function successfully return a valid SPtr to the requested ISP2
            //  User Should Handle:
            //      Retry-able:
            //          SF_STATUS_NOT_READABLE: Partition is not readable
            //          SF_STATUS_OBJECT_CLOSED: StateManager is closed
            //      Failed:
            //
            //  User should not handle:
            //      SF_STATUS_INVALID_NAME_URI: Input invalid Name
            //      STATUS_INSUFFICIENT_RESOURCES: Out of memory to allocate
            ktl::StatusCode Get(
                KUriView const & stateProviderName,
                TxnReplicator::IStateProvider2::SPtr & stateProvider) noexcept override;

            /// <summary>
            /// Gets state providers registered with the state manager.
            /// </summary>
            // Error Code Info:
            //  Success: 
            //      STATUS_SUCCESS: Indicates function successfully return a valid enumerator sptr
            //  User Should Handle:
            //      Retry-able:
            //          SF_STATUS_OBJECT_CLOSED: StateManager is closed
            //      Failed:
            //
            //  User should not handle:
            //      STATUS_INSUFFICIENT_RESOURCES: Out of memory to allocate
            ktl::StatusCode CreateEnumerator(
                bool parentsOnly,
                Data::IEnumerator<Data::KeyValuePair<KUri::CSPtr, TxnReplicator::IStateProvider2::SPtr>>::SPtr & outEnumerator) noexcept override;

            /// <summary>
            /// Adds a state provider to the state manager.
            /// </summary>
            // Error Code Info:
            //  Success: 
            //      STATUS_SUCCESS: Indicates function successfully add a state provider to state manager
            //  User Should Handle:
            //      Retry-able:
            //          SF_STATUS_NOT_PRIMARY: Partition access status is not primary
            //          SF_STATUS_OBJECT_CLOSED: StateManager is closed
            //          SF_STATUS_TIMEOUT: Function call timed out 
            //          STATUS_CANCELLED: Function canceled
            //      Failed:
            //          SF_STATUS_NAME_ALREADY_EXISTS: The state provider with specific name is already exist
            //  User should not handle:
            //      SF_STATUS_INVALID_NAME_URI: Input invalid Name
            //      STATUS_INSUFFICIENT_RESOURCES: Out of memory to allocate
            //      STATUS_INVALID_PARAMETER: Invalid initialization parameters
            ktl::Awaitable<ktl::StatusCode> AddAsync(
                TxnReplicator::Transaction & transaction,
                KUriView const & stateProviderName,
                KStringView const & stateProviderTypeName,
                Data::Utilities::OperationData const * const initializationParameters,
                Common::TimeSpan const & timeout,
                ktl::CancellationToken const & cancellationToken) noexcept override;

            /// <summary>
            // Removes a state provider from the state manager.
            /// </summary>
            // Error Code Info:
            //  Success: 
            //      STATUS_SUCCESS: Indicates function successfully add a state provider to state manager
            //  User Should Handle:
            //      Retry-able:
            //          SF_STATUS_NOT_PRIMARY: Partition access status is not primary
            //          SF_STATUS_OBJECT_CLOSED: StateManager is closed
            //          SF_STATUS_TIMEOUT: Function call timed out 
            //          STATUS_CANCELLED: Function canceled
            //      Failed:
            //          SF_STATUS_NAME_DOES_NOT_EXIST: The state provider with specific name does not exist
            //  User should not handle:
            //      SF_STATUS_INVALID_NAME_URI: Input invalid Name
            //      STATUS_INSUFFICIENT_RESOURCES: Out of memory to allocate
            ktl::Awaitable<ktl::StatusCode> RemoveAsync(
                TxnReplicator::Transaction & transaction,
                KUriView const & stateProviderName,
                Common::TimeSpan const & timeout,
                ktl::CancellationToken const & cancellationToken) noexcept override;

            /// <summary>
            // Gets or Adds state provider.
            /// </summary>
            // Error Code Info:
            //  Success: 
            //      STATUS_SUCCESS: Indicates function successfully add or get a state provider to/from state manager
            //  User Should Handle:
            //      Retry-able:
            //          SF_STATUS_NOT_PRIMARY: Partition access status is not primary
            //          SF_STATUS_NOT_READABLE: Partition is not readable
            //          SF_STATUS_OBJECT_CLOSED: StateManager is closed
            //          SF_STATUS_TIMEOUT: Function call timed out 
            //          STATUS_CANCELLED: Function canceled
            //      Failed:
            //
            //  User should not handle:
            //      SF_STATUS_INVALID_NAME_URI: Input invalid Name
            //      STATUS_INSUFFICIENT_RESOURCES: Out of memory to allocate
            //      STATUS_INVALID_PARAMETER: Invalid initialization parameters
            ktl::Awaitable<ktl::StatusCode> GetOrAddAsync(
                TxnReplicator::Transaction & transaction,
                KUriView const & stateProviderName,
                KStringView const & stateProviderTypeName,
                TxnReplicator::IStateProvider2::SPtr & stateProvider,
                bool & alreadyExist,
                Utilities::OperationData const * const initializationParameters,
                Common::TimeSpan const & timeout,
                ktl::CancellationToken const & cancellationToken) noexcept override;

        public: // ITransactionStateManager APIs (Interface between Transaction and StateManager)
            ktl::StatusCode SingleOperationTransactionAbortUnlock(
                std::int64_t stateProviderId,
                TxnReplicator::OperationContext const & operationContext) noexcept override;

            ktl::StatusCode ErrorIfStateProviderIsNotRegistered(
                std::int64_t stateProviderId,
                std::int64_t transactionId) noexcept override;

            ktl::Awaitable<ktl::StatusCode> BeginTransactionAsync(
                TxnReplicator::Transaction & transaction,
                std::int64_t stateProviderId,
                Utilities::OperationData const * const metaData,
                Utilities::OperationData const * const undo,
                Utilities::OperationData const * const redo,
                TxnReplicator::OperationContext const * const operationContext,
                FABRIC_SEQUENCE_NUMBER & commitLsn) noexcept override;

            ktl::StatusCode BeginTransaction(
                TxnReplicator::Transaction & transaction,
                std::int64_t stateProviderId,
                Utilities::OperationData const * const metaData,
                Utilities::OperationData const * const undo,
                Utilities::OperationData const * const redo,
                TxnReplicator::OperationContext const * const operationContext) noexcept override;

            ktl::StatusCode AddOperation(
                TxnReplicator::Transaction & transaction,
                std::int64_t stateProviderId,
                Utilities::OperationData const * const metaData,
                Utilities::OperationData const * const undo,
                Utilities::OperationData const * const redo,
                TxnReplicator::OperationContext const * const operationContext) noexcept override;

            ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
                TxnReplicator::AtomicOperation & atomicOperation,
                std::int64_t stateProviderId,
                Utilities::OperationData const * const metaData,
                Utilities::OperationData const * const  undo,
                Utilities::OperationData const * const  redo,
                TxnReplicator::OperationContext const * const operationContext,
                FABRIC_SEQUENCE_NUMBER & commitLsn) noexcept override;

            ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
                TxnReplicator::AtomicRedoOperation & atomicRedoOperation,
                std::int64_t stateProviderId,
                Utilities::OperationData const * const metaData,
                Utilities::OperationData const * const  redo,
                TxnReplicator::OperationContext const * const operationContext,
                FABRIC_SEQUENCE_NUMBER & commitLsn) noexcept override;
        
        public: // TxnReplicator::IStateProviderManager (Interface between LoggingReplicator and StateManager)
            ktl::Awaitable<ktl::StatusCode> ApplyAsync(
                std::int64_t logicalSequenceNumber,
                TxnReplicator::TransactionBase const & transactionBase,
                TxnReplicator::ApplyContext::Enum applyContext,
                Data::Utilities::OperationData const * const metadataPtr,
                Data::Utilities::OperationData const * const dataPtr,
                TxnReplicator::OperationContext::CSPtr & result) noexcept override;

            ktl::StatusCode Unlock(TxnReplicator::OperationContext const & operationContext) noexcept override;

            ktl::StatusCode PrepareCheckpoint(std::int64_t checkpointLSN) noexcept override;

            ktl::Awaitable<ktl::StatusCode> PerformCheckpointAsync(
                ktl::CancellationToken const & cancellationToken) noexcept override;

            ktl::Awaitable<ktl::StatusCode> CompleteCheckpointAsync(
                ktl::CancellationToken const & cancellationToken) noexcept override;

            ktl::Awaitable<ktl::StatusCode> BackupCheckpointAsync(
                KString const & backupDirectory,
                ktl::CancellationToken const & cancellationToken) noexcept override;

            ktl::Awaitable<ktl::StatusCode> RestoreCheckpointAsync(
                KString const & backupDirectory,
                ktl::CancellationToken const & cancellationToken) noexcept override;

            ktl::StatusCode GetCurrentState(
                FABRIC_REPLICA_ID targetReplicaId,
                TxnReplicator::OperationDataStream::SPtr & result) noexcept override;

            ktl::Awaitable<ktl::StatusCode> BeginSettingCurrentStateAsync() noexcept override;
            
            ktl::Awaitable<ktl::StatusCode> EndSettingCurrentState() noexcept override;

            ktl::Awaitable<ktl::StatusCode> SetCurrentStateAsync(
                std::int64_t stateRecordNumber,
                Data::Utilities::OperationData const & data) noexcept override;

        protected:
            void OnServiceOpen() override;
            void OnServiceClose() override;

        private:
            static KString::CSPtr CreateReplicaFolderPath(
                wchar_t const * workFolder,
                KGuid partitionId,
                FABRIC_REPLICA_ID replicaId,
                KAllocator & allocator);

        private: // Constructor.
            FAILABLE StateManager(
                Utilities::PartitionedReplicaId const & traceId,
                TxnReplicator::IRuntimeFolders & runtimeFolders,
                Data::Utilities::IStatefulPartition & partition,
                IStateProvider2Factory & stateProviderFactoryFunction,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                bool hasPersistedState) noexcept;

        private: // Methods
            ktl::Task OnServiceOpenAsync() noexcept;
            ktl::Task OnServiceCloseAsync() noexcept;

            ktl::StatusCode CreateInternalEnumerator(
                bool parentsOnly,
                Data::IEnumerator<Data::KeyValuePair<KUri::CSPtr, TxnReplicator::IStateProvider2::SPtr>>::SPtr & outEnumerator) noexcept;

            // Combined operations
            ktl::Awaitable<void> CleanUpIncompleteRestoreAsync(ktl::CancellationToken const & cancellationToken);

            [[nodiscard]] ktl::Awaitable<ktl::StatusCode> AddSingleAsync(
                TxnReplicator::Transaction & transaction,
                KUri const & stateProviderName,
                KString const & stateProviderTypeName,
                Data::Utilities::OperationData const * const initializationParameters,
                TxnReplicator::IStateProvider2 & stateProvider,
                std::int64_t stateProviderId,
                bool shouldAcquireLock,
                std::int64_t parentId,
                Common::TimeSpan const & timeout,
                ktl::CancellationToken const & cancellationToken) noexcept;

            [[nodiscard]] ktl::Awaitable<ktl::StatusCode> RemoveSingleAsync(
                TxnReplicator::Transaction & transaction,
                KUri const & stateProviderName,
                Common::TimeSpan const & timeout,
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> ReplicateAsync(
                TxnReplicator::Transaction & transaction,
                Utilities::OperationData const & metadataOperation,
                Utilities::OperationData const * const redoOperation,
                Common::TimeSpan const & timeout,
                ktl::CancellationToken const & cancellationToken) noexcept;

            struct UriHash
            {
                size_t operator()(KUri::CSPtr const& uri) const { return K_DefaultHashFunction(uri); }
            };
            struct UriEqual
            {
                bool operator()(KUri::CSPtr const& a, KUri::CSPtr const& b) const { return a->Compare(*b); }
            };
            using Children = std::unordered_map<KUri::CSPtr, StateProviderInfoInternal, UriHash, UriEqual>;

            // Calls on a State Provider
            // Port Note: Not static so that we do not need to pass the trace type.
            ktl::StatusCode GetChildren(
                TxnReplicator::IStateProvider2 & root,
                Children & children) noexcept;
            
            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyAsync(
                FABRIC_SEQUENCE_NUMBER sequenceNumber,
                TxnReplicator::TransactionBase const & transactionBase,
                TxnReplicator::ApplyContext::Enum applyContext,
                std::int64_t stateProviderId,
                Utilities::OperationData const * const metadataPtr,
                Utilities::OperationData const * const dataPtr);

            void AddChildrenToList(
                Metadata & metadata,
                std::vector<Metadata::SPtr>& children);
        
        private: // Helper functions
            ktl::StatusCode Copy(
                KUriView const & uriView,
                KUri::CSPtr & copyStateProviderName) const noexcept;

            ktl::StatusCode Copy(
                KStringView const & stringView,
                KString::CSPtr & copyString) const noexcept;

            ktl::Awaitable<ktl::StatusCode> AcquireChangeRoleLockAsync() noexcept;
            void ReleaseChangeRoleLock() noexcept;

            inline TxnReplicator::ILoggingReplicator::SPtr GetReplicator() const;

            void TraceException(
                std::wstring const & message,
                ktl::Exception const & exception) const noexcept;

            void TraceException(
                std::int64_t stateProviderID,
                Common::WStringLiteral const & message,
                ktl::Exception const & exception) const noexcept;

            void TraceError(
                std::wstring const & message,
                ktl::StatusCode status) const noexcept;

            [[nodiscard]] ktl::StatusCode IsRegistered(
                std::int64_t stateProviderId,
                bool checkForDeleting,
                std::int64_t transactionId) noexcept;

            [[nodiscard]] ktl::StatusCode CheckIfNameIsValid(
                KUriView const & stateProviderName,
                bool stateManagerNameAllowed) const noexcept;

            [[nodiscard]] ktl::StatusCode CheckIfReadable(KUriView const & stateProviderName) const noexcept;

            [[nodiscard]] ktl::StatusCode CheckIfWritable(
                Common::StringLiteral const & apiName,
                TxnReplicator::Transaction const & transaction,
                KUriView const & stateProviderName) const noexcept;

            void ReleaseLockAndThrowIfOnFailure(
                std::int64_t transactionId,
                StateManagerLockContext & stateManagerLockContext,
                ktl::StatusCode status) const;

            // Port Note: Removed service name since it is not useful. 
            // This would be breaking change if we want to keep backwards compat.
            // Port Note: Renamed to *FileName since it does not actually get the file path but just the name.
            KString::CSPtr CreateStateProviderWorkDirectory(
                std::int64_t stateProviderId);

            KString::CSPtr GetStateProviderWorkDirectory(
                std::int64_t stateProviderId) const;

            bool TryDeleteStateProviderWorkDirectory(
                std::int64_t stateProviderId);

            // This function converts Version 0 state provider folder structures to Version 1.
            // Version 0: ~work/<pid>_<rid>_<spid>
            // Version 1: ~work/<pid>_<rid>/<spid>
            ktl::StatusCode UpgradeStateProviderFolderFrom0to1IfNecessary(
                std::int64_t stateProviderId,
                KString const & destination,
                bool & isMoved) noexcept;

            ktl::StatusCode GetVersion0StateProviderFolderPath(
                std::int64_t stateProviderId,
                std::wstring & path) noexcept;

            std::unordered_set<std::wstring> GetCurrentStateProviderDirectories();

            std::int64_t CreateStateProviderId() noexcept;

            void UpdateLastStateProviderId(std::int64_t id) noexcept;

            ktl::Awaitable<void> CleanUpMetadataAsync(
                ktl::CancellationToken const & cancellationToken);

            void RemoveUnreferencedStateProviders();

            ktl::Awaitable<void> CloseOpenedStateProviderOnFailureAsync(
                Metadata & metadata) noexcept;

        private:
            ktl::Awaitable<void> InitializeStateProvidersAsync(
                Metadata & metadata,
                bool shouldMetadataBeAdded);

        private: // Single State Provider Dispatcher.
            std::vector<Metadata::SPtr> InitializeStateProvidersInOrder(Metadata & metadata);

        private: // Multiple State Provider Dispatcher
            // Calls on the state Providers.
            // 11908658: Should be in StateProviderManager/Dispatcher.
            ktl::Awaitable<ktl::StatusCode> OpenStateProvidersAsync(
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> ChangeRoleOnStateProvidersAsync(
                FABRIC_REPLICA_ROLE newRole,
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> ChangeRoleToNoneOnDeletedStateProvidersAsync(
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> CloseStateProvidersAsync(
                ktl::CancellationToken const & cancellationToken) noexcept;

            void AbortStateProviders() noexcept;

        private: // Multiple State Provider Checkpoint Operation Dispatcher
            ktl::Awaitable<ktl::StatusCode> RecoverStateProvidersAsync(
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> RestoreStateProvidersAsync(
                KString const & backupDirectory,
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::StatusCode PrepareCheckpointOnStateProviders(
                FABRIC_SEQUENCE_NUMBER checkpointLSN) noexcept;

            ktl::Awaitable<ktl::StatusCode> PerformCheckpointOnStateProvidersAsync(
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> CompleteCheckpointOnStateProvidersAsync(
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> RemoveStateOnStateProvidersAsync(
                ktl::CancellationToken const & cancellationToken) noexcept;

        private: // Local State Manager Operations
            ktl::Awaitable<void> RecoverStateManagerCheckpointAsync(ktl::CancellationToken const & cancellationToken);

            void BeginSetCurrentLocalState();

            ktl::Awaitable<void> SetCurrentLocalStateAsync(
                std::int64_t stateRecordNumber,
                Utilities::OperationData const & data,
                ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<void> CopyToLocalStateAsync(
                SerializableMetadata const & serializableMetadata,
                ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> EndSettingCurrentLocalStateAsync(
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnLocalStateAsync(
                FABRIC_SEQUENCE_NUMBER applyLSN,
                TxnReplicator::TransactionBase const & transactionBase,
                TxnReplicator::ApplyContext::Enum applyContext,
                Utilities::OperationData const * const metadataPtr,
                Utilities::OperationData const * const dataPtr);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnPrimaryAsync(
                FABRIC_SEQUENCE_NUMBER applyLSN,
                TxnReplicator::TransactionBase const & transactionBase,
                TxnReplicator::ApplyContext::Enum applyContext,
                MetadataOperationData const & metdataOperationData,
                Utilities::OperationData const * const dataPtr);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnPrimaryInsertAsync(
                FABRIC_SEQUENCE_NUMBER applyLSN,
                TxnReplicator::TransactionBase const & transactionBase,
                TxnReplicator::ApplyContext::Enum applyContext,
                MetadataOperationData const & metdataOperationData,
                RedoOperationData const & redoOperationData,
                Metadata & metadata);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnPrimaryDeleteAsync(
                FABRIC_SEQUENCE_NUMBER applyLSN,
                TxnReplicator::TransactionBase const & transactionBase,
                TxnReplicator::ApplyContext::Enum applyContext,
                MetadataOperationData const & metdataOperationData,
                Metadata & metadata);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnFalseProgressAsync(
                FABRIC_SEQUENCE_NUMBER applyLSN,
                TxnReplicator::TransactionBase const & transactionBase,
                TxnReplicator::ApplyContext::Enum applyContext,
                MetadataOperationData const & metdataOperationData);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnSecondaryAsync(
                FABRIC_SEQUENCE_NUMBER applyLSN,
                TxnReplicator::TransactionBase const & transactionBase,
                TxnReplicator::ApplyContext::Enum applyContext,
                MetadataOperationData const & metdataOperationData,
                Utilities::OperationData const * const dataPtr);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnSecondaryInsertAsync(
                FABRIC_SEQUENCE_NUMBER applyLSN,
                TxnReplicator::TransactionBase const & transactionBase,
                TxnReplicator::ApplyContext::Enum applyContext,
                MetadataOperationData const & metdataOperationData,
                RedoOperationData const & redoOperationData);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnSecondaryDeleteAsync(
                FABRIC_SEQUENCE_NUMBER applyLSN,
                TxnReplicator::TransactionBase const & transactionBase,
                TxnReplicator::ApplyContext::Enum applyContext,
                MetadataOperationData const & metdataOperationData);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnRecoveryAsync(
                FABRIC_SEQUENCE_NUMBER applyLSN,
                TxnReplicator::TransactionBase const & transactionBase,
                TxnReplicator::ApplyContext::Enum applyContext,
                MetadataOperationData const & metdataOperationData,
                Utilities::OperationData const * const dataPtr);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnRecoveryInsertAsync(
                FABRIC_SEQUENCE_NUMBER applyLSN,
                TxnReplicator::TransactionBase const & transactionBase,
                TxnReplicator::ApplyContext::Enum applyContext,
                MetadataOperationData const & metdataOperationData,
                RedoOperationData const & redoOperationData);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnRecoveryRemoveAsync(
                FABRIC_SEQUENCE_NUMBER applyLSN,
                TxnReplicator::TransactionBase const & transactionBase,
                TxnReplicator::ApplyContext::Enum applyContext,
                MetadataOperationData const & metdataOperationData);

            ktl::StatusCode UnlockOnLocalState(
                NamedOperationContext const & namedOPerationContext) noexcept;

        private:
            FABRIC_REPLICA_ROLE GetCurrentRole() const noexcept;

        private: // Notifications
            // Rebuild notification.
            ktl::StatusCode NotifyStateManagerStateChanged(
                Data::IEnumerator<Data::KeyValuePair<KUri::CSPtr, TxnReplicator::IStateProvider2::SPtr>> & stateProviders) noexcept;

            ktl::StatusCode NotifyStateManagerStateChanged(
                TxnReplicator::TransactionBase const & transactionBase,
                KUri const & name,
                TxnReplicator::IStateProvider2 & stateProvider,
                std::int64_t parentStateProviderId,
                NotifyStateManagerChangedAction::Enum action) noexcept;

        private: // Private static const member
            static KStringView const InsertOperation;
            static KStringView const DeleteOperation;

        private: // Const member variables
            std::int64_t const EmptyStateProviderId = 0;

            // Version of the code.
            std::int32_t const version_ = Constants::CurrentVersion;

            // Note: Today this is trace rate instead of max.
            std::uint32_t const MaxRetryCount = 16;

            std::uint32_t const StartingBackOffInMs = 8;

            // Max back off in milliseconds.
            std::uint32_t const MaxBackOffInMs = 4 * 1024;

        private: // Initializer list initialized.
            TxnReplicator::IRuntimeFolders::SPtr const runtimeFolders_;
            Data::Utilities::IStatefulPartition::SPtr const partitionSPtr_;
            KString::CSPtr const workDirectoryPath_;
            TxnReplicator::TRInternalSettingsSPtr const transactionalReplicatorConfig_;

            ApiDispatcher::SPtr const apiDispatcher_;
            SerializationMode::Enum const serializationMode_;

            // Note: There is a bug in the managed code that it uses IStateProvider2 
            // which is not equatable and may not implement hash function.
            // So instead, we use state provider id here.
            std::vector<Metadata::CSPtr> copyProgressArray_;

            Utilities::ThreadSafeSPtrCache<TxnReplicator::IStateManagerChangeHandler> changeHandlerCache_;

            bool hasPersistedState_ = true;

        private: // In-class member initialized
            OpenParameters::CSPtr openParametersSPtr_ = nullptr;

        private: // StateProviderId Lock and variables protected by it.
            std::mutex stateProviderIdLock_;
            std::int64_t lastStateProviderId_ = -1;

        private: // Role Lock and variables protected by it.
            mutable std::shared_mutex roleLock_;
            bool changeRoleCompleted_ = true;
            FABRIC_REPLICA_ROLE role_ = FABRIC_REPLICA_ROLE_UNKNOWN;

        private: // Constructor initialized.
            KSharedPtr<MetadataManager> metadataManagerSPtr_;
            KSharedPtr<CheckpointManager> checkpointManagerSPtr_;

            // 11908685: Use KAsyncLock instead since it is write only and timeout is not required.
            Utilities::ReaderWriterAsyncLock::SPtr changeRoleLockSPtr_;

        private: // Initialized at initialize
            KWeakRef<TxnReplicator::ITransactionalReplicator>::SPtr transactionalReplicatorWRef_;
            KWeakRef<TxnReplicator::ILoggingReplicator>::SPtr loggingReplicatorWRef_;
        };
    }
}

#define ApiEntry() \
    if (!this->TryAcquireServiceActivity()) \
    { \
        throw Exception(Data::Utilities::StatusConverter::ObjectClosed);\
    } \
    KFinally([&] \
    { \
        this->ReleaseServiceActivity(); \
    }) 

#define ApiEntryAsync() \
    if (!this->TryAcquireServiceActivity()) \
    { \
        co_return Data::Utilities::StatusConverter::ObjectClosed;\
    } \
    KFinally([&] \
    { \
        this->ReleaseServiceActivity(); \
    }) 

#define ApiEntryReturn() \
    if (!this->TryAcquireServiceActivity()) \
    { \
        return Data::Utilities::StatusConverter::ObjectClosed; \
    } \
    KFinally([&] \
    { \
        this->ReleaseServiceActivity(); \
    })
