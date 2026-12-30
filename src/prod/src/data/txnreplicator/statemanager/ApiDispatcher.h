// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <span>

namespace Data
{
    namespace StateManager
    {
        //
        // Dispatches APIs to the State Provider 2.
        //
        class ApiDispatcher final :
            public KObject<ApiDispatcher>,
            public KShared<ApiDispatcher>,
            public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::SM>
        {
            K_FORCE_SHARED(ApiDispatcher);

        public:
            enum FailureAction
            {
                Throw = 0,                  // Just throw
                AbortStateProvider = 1,     // Abort the state provider
            };

        public:
            static SPtr Create(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ IStateProvider2Factory & stateProviderFactory,
                /* [in] */ KAllocator & allocator);

        public: // Factory APIs
             ktl::StatusCode CreateStateProvider(
                /* [in] */ KUri const & name,
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ KString const & typeString,
                /* [in][optional] */ Utilities::OperationData const * const initializationParameters,
                /* [out] */ TxnReplicator::IStateProvider2::SPtr & outStateProvider) noexcept;

        public: // Single: Life cycle APIs 
            ktl::StatusCode Initialize(
                /* [in] */ Metadata const & metadata,
                /* [in] */ KWeakRef<TxnReplicator::ITransactionalReplicator> & transactionalReplicatorWRef,
                /* [in] */ KStringView const & workFolder,
                /* [in][optional] */ KSharedArray<TxnReplicator::IStateProvider2::SPtr> const * const children) noexcept;

            ktl::Awaitable<ktl::StatusCode> OpenAsync(
                /* [in] */ Metadata const & metadata,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> ChangeRoleAsync(
                /* [in] */ Metadata const & metadata,
                /* [in] */ FABRIC_REPLICA_ROLE role,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> CloseAsync(
                /* [in] */ Metadata const & metadata,
                /* [in] */ FailureAction failureAction,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            void Abort(
                /* [in] */ Metadata const & metadata) noexcept;

        public: // Checkpoint API
            ktl::Awaitable<ktl::StatusCode> RecoverCheckpointAsync(
                /* [in] */ Metadata const & metadata,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

        public: // Copy operations
            ktl::Awaitable<ktl::StatusCode> BeginSettingCurrentStateAsync(
                /* [in] */ Metadata const & metadata) noexcept;

            ktl::Awaitable<ktl::StatusCode> SetCurrentStateAsync(
                /* [in] */ Metadata const & metadata,
                /* [in] */ std::int64_t stateRecordNumber,
                /* [in] */ Data::Utilities::OperationData const & data,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> EndSettingCurrentStateAsync(
                /* [in] */ Metadata const & metadata,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

        public: // Multiple: Life cycle operations
            ktl::Awaitable<ktl::StatusCode> OpenAsync(
                /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> ChangeRoleAsync(
                /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
                /* [in] */ FABRIC_REPLICA_ROLE role,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> CloseAsync(
                /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
                /* [in] */ FailureAction failureAction,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            void Abort(
                /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
                /* [in] */ std::uint32_t startingIndex,
                /* [in] */ std::uint32_t count) noexcept;

            ktl::Awaitable<ktl::StatusCode> EndSettingCurrentStateAsync(
                /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

        public: // Multiple: Checkpoint operations
            ktl::StatusCode PrepareCheckpoint(
                /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
                /* [in] */ FABRIC_SEQUENCE_NUMBER checkpointLSN) noexcept;

            ktl::Awaitable<ktl::StatusCode> PerformCheckpointAsync(
                /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> CompleteCheckpointAsync(
                /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> RecoverCheckpointAsync(
                /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> RestoreCheckpointAsync(
                /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
                /* [in] */ std::span<KString::CSPtr const> backupDirectoryArray,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> RemoveStateAsync(
                /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

        public: // Remove State Provider operations.
            ktl::Awaitable<ktl::StatusCode> PrepareForRemoveAsync(
                /* [in] */ Metadata const & metadata,
                /* [in] */ TxnReplicator::Transaction const & transaction,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> RemoveStateAsync(
                /* [in] */ Metadata const & metadata,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

        private: // Checkpoint operations
            ktl::StatusCode PrepareCheckpoint(
                /* [in] */ Metadata const & metadata,
                /* [in] */ FABRIC_SEQUENCE_NUMBER checkpointLSN) noexcept;

            ktl::Awaitable<ktl::StatusCode> PerformCheckpointAsync(
                /* [in] */ Metadata const & metadata,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> CompleteCheckpointAsync(
                /* [in] */ Metadata const & metadata,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> RestoreCheckpointAsync(
                /* [in] */ Metadata const & metadata,
                /* [in] */ KString const & backupDirectory,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

        private:
            NOFAIL ApiDispatcher(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ IStateProvider2Factory & stateProviderFactory) noexcept;

        private:
            static Common::WStringLiteral const OpenAsync_FunctionName;
            static Common::WStringLiteral const CloseAsync_FunctionName;
            static Common::WStringLiteral const RecoverCheckpointAsync_FunctionName;
            static Common::WStringLiteral const PerformCheckpointAsync_FunctionName;
            static Common::WStringLiteral const CompleteCheckpointAsync_FunctionName;
            static Common::WStringLiteral const RestoreCheckpointAsync_FunctionName;
            static Common::WStringLiteral const BeginSettingCurrentState_FunctionName;
            static Common::WStringLiteral const EndSettingCurrentStateAsync_FunctionName;
            static Common::WStringLiteral const PrepareForRemoveAsync_FunctionName;
            static Common::WStringLiteral const RemoveStateAsync_FunctionName;

        private:
            IStateProvider2Factory::SPtr const stateProviderFactorySPtr_;
        };
    }
}
