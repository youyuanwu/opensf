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
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ TxnReplicator::IRuntimeFolders & runtimeFolders,
                /* [in] */ Data::Utilities::IStatefulPartition & partition,
                /* [in] */ IStateProvider2Factory & stateProviderFactory,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ bool hasPersistedState,
                /* [in] */ KAllocator& allocator,
                /* [out] */ SPtr & result) noexcept;

            void Initialize(
                /* [in] */ TxnReplicator::ITransactionalReplicator & transactionalReplicator,
                /* [in] */ TxnReplicator::ILoggingReplicator & loggingReplicator) override;

            ktl::Awaitable<ktl::StatusCode> OpenAsync(
                /* [in] */ bool completeCheckpoint,
                /* [in] */ bool cleanupRestore,
                /* [in] */ ktl::CancellationToken & cancellationToken) noexcept override;

            ktl::Awaitable<void> ChangeRoleAsync(
                /* [in] */ FABRIC_REPLICA_ROLE newRole,
                /* [in] */ ktl::CancellationToken & cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> CloseAsync(
                /* [in] */ ktl::CancellationToken & cancellationToken) noexcept override;

        public: // Notification APIs
            ktl::StatusCode RegisterStateManagerChangeHandler(
                /* [in] */ TxnReplicator::IStateManagerChangeHandler & stateManagerChangeHandler) noexcept override;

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
                /* [in] */ KUriView const & stateProviderName,
                /* [out] */ TxnReplicator::IStateProvider2::SPtr & stateProvider) noexcept override;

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
                /* [in] */ bool parentsOnly,
                /* [out] */ Data::IEnumerator<Data::KeyValuePair<KUri::CSPtr, TxnReplicator::IStateProvider2::SPtr>>::SPtr & outEnumerator) noexcept override;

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
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in] */ KUriView const & stateProviderName,
                /* [in] */ KStringView const & stateProviderTypeName,
                /* [in][optional] */ Data::Utilities::OperationData const * const initializationParameters,
                /* [in] */ Common::TimeSpan const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept override;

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
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in] */ KUriView const & stateProviderName,
                /* [in] */ Common::TimeSpan const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept override;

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
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in] */ KUriView const & stateProviderName,
                /* [in] */ KStringView const & stateProviderTypeName,
                /* [out] */ TxnReplicator::IStateProvider2::SPtr & stateProvider,
                /* [out] */ bool & alreadyExist,
                /* [in][optional] */ Utilities::OperationData const * const initializationParameters,
                /* [in] */ Common::TimeSpan const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept override;

        public: // ITransactionStateManager APIs (Interface between Transaction and StateManager)
            ktl::StatusCode SingleOperationTransactionAbortUnlock(
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ TxnReplicator::OperationContext const & operationContext) noexcept override;

            ktl::StatusCode ErrorIfStateProviderIsNotRegistered(
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ std::int64_t transactionId) noexcept override;

            ktl::Awaitable<ktl::StatusCode> BeginTransactionAsync(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in] */ std::int64_t stateProviderId,
                /* [in][optional] */ Utilities::OperationData const * const metaData,
                /* [in][optional] */ Utilities::OperationData const * const undo,
                /* [in][optional] */ Utilities::OperationData const * const redo,
                /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext,
                /* [out] */ FABRIC_SEQUENCE_NUMBER & commitLsn) noexcept override;

            ktl::StatusCode BeginTransaction(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in] */ std::int64_t stateProviderId,
                /* [in][optional] */ Utilities::OperationData const * const metaData,
                /* [in][optional] */ Utilities::OperationData const * const undo,
                /* [in][optional] */ Utilities::OperationData const * const redo,
                /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext) noexcept override;

            ktl::StatusCode AddOperation(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in] */ std::int64_t stateProviderId,
                /* [in][optional] */ Utilities::OperationData const * const metaData,
                /* [in][optional] */ Utilities::OperationData const * const undo,
                /* [in][optional] */ Utilities::OperationData const * const redo,
                /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext) noexcept override;

            ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
                /* [in] */ TxnReplicator::AtomicOperation & atomicOperation,
                /* [in] */ std::int64_t stateProviderId,
                /* [in][optional] */ Utilities::OperationData const * const metaData,
                /* [in][optional] */ Utilities::OperationData const * const  undo,
                /* [in][optional] */ Utilities::OperationData const * const  redo,
                /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext,
                /* [out] */ FABRIC_SEQUENCE_NUMBER & commitLsn) noexcept override;

            ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
                /* [in] */ TxnReplicator::AtomicRedoOperation & atomicRedoOperation,
                /* [in] */ std::int64_t stateProviderId,
                /* [in][optional] */ Utilities::OperationData const * const metaData,
                /* [in][optional] */ Utilities::OperationData const * const  redo,
                /* [out][optional] */ TxnReplicator::OperationContext const * const operationContext,
                /* [out] */ FABRIC_SEQUENCE_NUMBER & commitLsn) noexcept override;
        
        public: // TxnReplicator::IStateProviderManager (Interface between LoggingReplicator and StateManager)
            ktl::Awaitable<ktl::StatusCode> ApplyAsync(
                /* [in] */ std::int64_t logicalSequenceNumber,
                /* [in] */ TxnReplicator::TransactionBase const & transactionBase,
                /* [in] */ TxnReplicator::ApplyContext::Enum applyContext,
                /* [in][optional] */ Data::Utilities::OperationData const * const metadataPtr,
                /* [in][optional] */ Data::Utilities::OperationData const * const dataPtr,
                /* [out] */ TxnReplicator::OperationContext::CSPtr & result) noexcept override;

            ktl::StatusCode Unlock(/* [in] */ TxnReplicator::OperationContext const & operationContext) noexcept override;

            ktl::StatusCode PrepareCheckpoint(/* [in] */ std::int64_t checkpointLSN) noexcept override;

            ktl::Awaitable<ktl::StatusCode> PerformCheckpointAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept override;

            ktl::Awaitable<ktl::StatusCode> CompleteCheckpointAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept override;

            ktl::Awaitable<ktl::StatusCode> BackupCheckpointAsync(
                /* [in] */ KString const & backupDirectory,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept override;

            ktl::Awaitable<ktl::StatusCode> RestoreCheckpointAsync(
                /* [in] */ KString const & backupDirectory,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept override;

            ktl::StatusCode GetCurrentState(
                /* [in] */ FABRIC_REPLICA_ID targetReplicaId,
                /* [out] */ TxnReplicator::OperationDataStream::SPtr & result) noexcept override;

            ktl::Awaitable<ktl::StatusCode> BeginSettingCurrentStateAsync() noexcept override;
            
            ktl::Awaitable<ktl::StatusCode> EndSettingCurrentState() noexcept override;

            ktl::Awaitable<ktl::StatusCode> SetCurrentStateAsync(
                /* [in] */ std::int64_t stateRecordNumber,
                /* [in] */ Data::Utilities::OperationData const & data) noexcept override;

        protected:
            void OnServiceOpen() override;
            void OnServiceClose() override;

        private:
            static KString::CSPtr CreateReplicaFolderPath(
                /* [in] */ wchar_t const * workFolder,
                /* [in] */ KGuid partitionId,
                /* [in] */ FABRIC_REPLICA_ID replicaId,
                /* [in] */ KAllocator & allocator);

        private: // Constructor.
            FAILABLE StateManager(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ TxnReplicator::IRuntimeFolders & runtimeFolders,
                /* [in] */ Data::Utilities::IStatefulPartition & partition,
                /* [in] */ IStateProvider2Factory & stateProviderFactoryFunction,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ bool hasPersistedState) noexcept;

        private: // Methods
            ktl::Task OnServiceOpenAsync() noexcept;
            ktl::Task OnServiceCloseAsync() noexcept;

            ktl::StatusCode CreateInternalEnumerator(
                /* [in] */ bool parentsOnly,
                Data::IEnumerator<Data::KeyValuePair<KUri::CSPtr, TxnReplicator::IStateProvider2::SPtr>>::SPtr & outEnumerator) noexcept;

            // Combined operations
            ktl::Awaitable<void> CleanUpIncompleteRestoreAsync(/* [in] */ ktl::CancellationToken const & cancellationToken);

            [[nodiscard]] ktl::Awaitable<ktl::StatusCode> AddSingleAsync(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in] */ KUri const & stateProviderName,
                /* [in] */ KString const & stateProviderTypeName,
                /* [in][optional] */ Data::Utilities::OperationData const * const initializationParameters,
                /* [in] */ TxnReplicator::IStateProvider2 & stateProvider,
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ bool shouldAcquireLock,
                /* [in] */ std::int64_t parentId,
                /* [in] */ Common::TimeSpan const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            [[nodiscard]] ktl::Awaitable<ktl::StatusCode> RemoveSingleAsync(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in] */ KUri const & stateProviderName,
                /* [in] */ Common::TimeSpan const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> ReplicateAsync(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in] */ Utilities::OperationData const & metadataOperation,
                /* [in] */ Utilities::OperationData const * const redoOperation,
                /* [in] */ Common::TimeSpan const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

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
                /* [in] */ TxnReplicator::IStateProvider2 & root,
                /* [in][out] */ Children & children) noexcept;
            
            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyAsync(
                /* [in] */ FABRIC_SEQUENCE_NUMBER sequenceNumber,
                /* [in] */ TxnReplicator::TransactionBase const & transactionBase,
                /* [in] */ TxnReplicator::ApplyContext::Enum applyContext,
                /* [in] */ std::int64_t stateProviderId,
                /* [in][optional] */ Utilities::OperationData const * const metadataPtr,
                /* [in][optional] */ Utilities::OperationData const * const dataPtr);

            void AddChildrenToList(
                /* [in] */ Metadata & metadata,
                /* [in][out] */ std::vector<Metadata::SPtr>& children);
        
        private: // Helper functions
            ktl::StatusCode Copy(
                /* [in] */ KUriView const & uriView,
                /* [out] */ KUri::CSPtr & copyStateProviderName) const noexcept;

            ktl::StatusCode Copy(
                /* [in] */ KStringView const & stringView,
                /* [out] */ KString::CSPtr & copyString) const noexcept;

            ktl::Awaitable<ktl::StatusCode> AcquireChangeRoleLockAsync() noexcept;
            void ReleaseChangeRoleLock() noexcept;

            inline TxnReplicator::ILoggingReplicator::SPtr GetReplicator() const;

            void TraceException(
                /* [in] */ std::wstring const & message,
                /* [in] */ ktl::Exception const & exception) const noexcept;

            void TraceException(
                /* [in] */ std::int64_t stateProviderID,
                /* [in] */ Common::WStringLiteral const & message,
                /* [in] */ ktl::Exception const & exception) const noexcept;

            void TraceError(
                /* [in] */ std::wstring const & message,
                /* [in] */ ktl::StatusCode status) const noexcept;

            [[nodiscard]] ktl::StatusCode IsRegistered(
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ bool checkForDeleting,
                /* [in] */ std::int64_t transactionId) noexcept;

            [[nodiscard]] ktl::StatusCode CheckIfNameIsValid(
                /* [in] */ KUriView const & stateProviderName,
                /* [in] */ bool stateManagerNameAllowed) const noexcept;

            [[nodiscard]] ktl::StatusCode CheckIfReadable(/* [in] */ KUriView const & stateProviderName) const noexcept;

            [[nodiscard]] ktl::StatusCode CheckIfWritable(
                /* [in] */ Common::StringLiteral const & apiName,
                /* [in] */ TxnReplicator::Transaction const & transaction,
                /* [in] */ KUriView const & stateProviderName) const noexcept;

            void ReleaseLockAndThrowIfOnFailure(
                /* [in] */ std::int64_t transactionId,
                /* [in] */ StateManagerLockContext & stateManagerLockContext,
                /* [in] */ ktl::StatusCode status) const;

            // Port Note: Removed service name since it is not useful. 
            // This would be breaking change if we want to keep backwards compat.
            // Port Note: Renamed to *FileName since it does not actually get the file path but just the name.
            KString::CSPtr CreateStateProviderWorkDirectory(
                /* [in] */ std::int64_t stateProviderId);

            KString::CSPtr GetStateProviderWorkDirectory(
                /* [in] */ std::int64_t stateProviderId) const;

            bool TryDeleteStateProviderWorkDirectory(
                /* [in] */ std::int64_t stateProviderId);

            // This function converts Version 0 state provider folder structures to Version 1.
            // Version 0: ~work/<pid>_<rid>_<spid>
            // Version 1: ~work/<pid>_<rid>/<spid>
            ktl::StatusCode UpgradeStateProviderFolderFrom0to1IfNecessary(
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ KString const & destination,
                /* [out] */ bool & isMoved) noexcept;

            ktl::StatusCode GetVersion0StateProviderFolderPath(
                /* [in] */ std::int64_t stateProviderId,
                /* [out] */ std::wstring & path) noexcept;

            std::unordered_set<std::wstring> GetCurrentStateProviderDirectories();

            std::int64_t CreateStateProviderId() noexcept;

            void UpdateLastStateProviderId(/* [in] */ std::int64_t id) noexcept;

            ktl::Awaitable<void> CleanUpMetadataAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            void RemoveUnreferencedStateProviders();

            ktl::Awaitable<void> CloseOpenedStateProviderOnFailureAsync(
                /* [in] */ Metadata & metadata) noexcept;

        private:
            ktl::Awaitable<void> InitializeStateProvidersAsync(
                /* [in] */ Metadata & metadata,
                /* [in] */ bool shouldMetadataBeAdded);

        private: // Single State Provider Dispatcher.
            std::vector<Metadata::SPtr> InitializeStateProvidersInOrder(/* [in] */ Metadata & metadata);

        private: // Multiple State Provider Dispatcher
            // Calls on the state Providers.
            // 11908658: Should be in StateProviderManager/Dispatcher.
            ktl::Awaitable<ktl::StatusCode> OpenStateProvidersAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> ChangeRoleOnStateProvidersAsync(
                /* [in] */ FABRIC_REPLICA_ROLE newRole,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> ChangeRoleToNoneOnDeletedStateProvidersAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> CloseStateProvidersAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            void AbortStateProviders() noexcept;

        private: // Multiple State Provider Checkpoint Operation Dispatcher
            ktl::Awaitable<ktl::StatusCode> RecoverStateProvidersAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> RestoreStateProvidersAsync(
                /* [in] */ KString const & backupDirectory,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::StatusCode PrepareCheckpointOnStateProviders(
                /* [in] */ FABRIC_SEQUENCE_NUMBER checkpointLSN) noexcept;

            ktl::Awaitable<ktl::StatusCode> PerformCheckpointOnStateProvidersAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> CompleteCheckpointOnStateProvidersAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> RemoveStateOnStateProvidersAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

        private: // Local State Manager Operations
            ktl::Awaitable<void> RecoverStateManagerCheckpointAsync(/* [in] */ ktl::CancellationToken const & cancellationToken);

            void BeginSetCurrentLocalState();

            ktl::Awaitable<void> SetCurrentLocalStateAsync(
                /* [in] */ std::int64_t stateRecordNumber,
                /* [in] */ Utilities::OperationData const & data,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<void> CopyToLocalStateAsync(
                /* [in] */ SerializableMetadata const & serializableMetadata,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<ktl::StatusCode> EndSettingCurrentLocalStateAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnLocalStateAsync(
                /* [in] */ FABRIC_SEQUENCE_NUMBER applyLSN,
                /* [in] */ TxnReplicator::TransactionBase const & transactionBase,
                /* [in] */ TxnReplicator::ApplyContext::Enum applyContext,
                /* [in][optional] */ Utilities::OperationData const * const metadataPtr,
                /* [in][optional] */ Utilities::OperationData const * const dataPtr);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnPrimaryAsync(
                /* [in] */ FABRIC_SEQUENCE_NUMBER applyLSN,
                /* [in] */ TxnReplicator::TransactionBase const & transactionBase,
                /* [in] */ TxnReplicator::ApplyContext::Enum applyContext,
                /* [in] */ MetadataOperationData const & metdataOperationData,
                /* [in] */ Utilities::OperationData const * const dataPtr);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnPrimaryInsertAsync(
                /* [in] */ FABRIC_SEQUENCE_NUMBER applyLSN,
                /* [in] */ TxnReplicator::TransactionBase const & transactionBase,
                /* [in] */ TxnReplicator::ApplyContext::Enum applyContext,
                /* [in] */ MetadataOperationData const & metdataOperationData,
                /* [in] */ RedoOperationData const & redoOperationData,
                /* [in] */ Metadata & metadata);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnPrimaryDeleteAsync(
                /* [in] */ FABRIC_SEQUENCE_NUMBER applyLSN,
                /* [in] */ TxnReplicator::TransactionBase const & transactionBase,
                /* [in] */ TxnReplicator::ApplyContext::Enum applyContext,
                /* [in] */ MetadataOperationData const & metdataOperationData,
                /* [in] */ Metadata & metadata);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnFalseProgressAsync(
                /* [in] */ FABRIC_SEQUENCE_NUMBER applyLSN,
                /* [in] */ TxnReplicator::TransactionBase const & transactionBase,
                /* [in] */ TxnReplicator::ApplyContext::Enum applyContext,
                /* [in] */ MetadataOperationData const & metdataOperationData);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnSecondaryAsync(
                /* [in] */ FABRIC_SEQUENCE_NUMBER applyLSN,
                /* [in] */ TxnReplicator::TransactionBase const & transactionBase,
                /* [in] */ TxnReplicator::ApplyContext::Enum applyContext,
                /* [in] */ MetadataOperationData const & metdataOperationData,
                /* [in] */ Utilities::OperationData const * const dataPtr);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnSecondaryInsertAsync(
                /* [in] */ FABRIC_SEQUENCE_NUMBER applyLSN,
                /* [in] */ TxnReplicator::TransactionBase const & transactionBase,
                /* [in] */ TxnReplicator::ApplyContext::Enum applyContext,
                /* [in] */ MetadataOperationData const & metdataOperationData,
                /* [in] */ RedoOperationData const & redoOperationData);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnSecondaryDeleteAsync(
                /* [in] */ FABRIC_SEQUENCE_NUMBER applyLSN,
                /* [in] */ TxnReplicator::TransactionBase const & transactionBase,
                /* [in] */ TxnReplicator::ApplyContext::Enum applyContext,
                /* [in] */ MetadataOperationData const & metdataOperationData);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnRecoveryAsync(
                /* [in] */ FABRIC_SEQUENCE_NUMBER applyLSN,
                /* [in] */ TxnReplicator::TransactionBase const & transactionBase,
                /* [in] */ TxnReplicator::ApplyContext::Enum applyContext,
                /* [in] */ MetadataOperationData const & metdataOperationData,
                /* [in] */ Utilities::OperationData const * const dataPtr);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnRecoveryInsertAsync(
                /* [in] */ FABRIC_SEQUENCE_NUMBER applyLSN,
                /* [in] */ TxnReplicator::TransactionBase const & transactionBase,
                /* [in] */ TxnReplicator::ApplyContext::Enum applyContext,
                /* [in] */ MetadataOperationData const & metdataOperationData,
                /* [in] */ RedoOperationData const & redoOperationData);

            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyOnRecoveryRemoveAsync(
                /* [in] */ FABRIC_SEQUENCE_NUMBER applyLSN,
                /* [in] */ TxnReplicator::TransactionBase const & transactionBase,
                /* [in] */ TxnReplicator::ApplyContext::Enum applyContext,
                /* [in] */ MetadataOperationData const & metdataOperationData);

            ktl::StatusCode UnlockOnLocalState(
                /* [in] */ NamedOperationContext const & namedOPerationContext) noexcept;

        private:
            FABRIC_REPLICA_ROLE GetCurrentRole() const noexcept;

        private: // Notifications
            // Rebuild notification.
            ktl::StatusCode NotifyStateManagerStateChanged(
                /* [in] */ Data::IEnumerator<Data::KeyValuePair<KUri::CSPtr, TxnReplicator::IStateProvider2::SPtr>> & stateProviders) noexcept;

            ktl::StatusCode NotifyStateManagerStateChanged(
                /* [in] */ TxnReplicator::TransactionBase const & transactionBase,
                /* [in] */ KUri const & name,
                /* [in] */ TxnReplicator::IStateProvider2 & stateProvider,
                /* [in] */ std::int64_t parentStateProviderId,
                /* [in] */ NotifyStateManagerChangedAction::Enum action) noexcept;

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
