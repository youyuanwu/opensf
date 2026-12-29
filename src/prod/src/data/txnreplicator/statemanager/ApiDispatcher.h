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
                Data::Utilities::PartitionedReplicaId const & traceId,
                IStateProvider2Factory & stateProviderFactory,
                KAllocator & allocator);

        public: // Factory APIs
             ktl::StatusCode CreateStateProvider(
                KUri const & name,
                std::int64_t stateProviderId,
                KString const & typeString,
                Utilities::OperationData const * const initializationParameters,
                TxnReplicator::IStateProvider2::SPtr & outStateProvider) noexcept;

        public: // Single: Life cycle APIs 
            ktl::StatusCode Initialize(
                Metadata const & metadata,
                KWeakRef<TxnReplicator::ITransactionalReplicator> & transactionalReplicatorWRef,
                KStringView const & workFolder,
                KSharedArray<TxnReplicator::IStateProvider2::SPtr> const * const children) noexcept;

            ktl::Awaitable<ktl::StatusCode> OpenAsync(
                Metadata const & metadata,
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> ChangeRoleAsync(
                Metadata const & metadata,
                FABRIC_REPLICA_ROLE role,
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> CloseAsync(
                Metadata const & metadata,
                FailureAction failureAction,
                ktl::CancellationToken const & cancellationToken) noexcept;

            void Abort(
                Metadata const & metadata) noexcept;

        public: // Checkpoint API
            ktl::Awaitable<ktl::StatusCode> RecoverCheckpointAsync(
                Metadata const & metadata,
                ktl::CancellationToken const & cancellationToken) noexcept;

        public: // Copy operations
            ktl::Awaitable<ktl::StatusCode> BeginSettingCurrentStateAsync(
                Metadata const & metadata) noexcept;

            ktl::Awaitable<ktl::StatusCode> SetCurrentStateAsync(
                Metadata const & metadata,
                std::int64_t stateRecordNumber,
                Data::Utilities::OperationData const & data,
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> EndSettingCurrentStateAsync(
                Metadata const & metadata,
                ktl::CancellationToken const & cancellationToken) noexcept;

        public: // Multiple: Life cycle operations
            ktl::Awaitable<ktl::StatusCode> OpenAsync(
                std::span<Metadata::CSPtr const> metadataArray,
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> ChangeRoleAsync(
                std::span<Metadata::CSPtr const> metadataArray,
                FABRIC_REPLICA_ROLE role,
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> CloseAsync(
                std::span<Metadata::CSPtr const> metadataArray,
                FailureAction failureAction,
                ktl::CancellationToken const & cancellationToken) noexcept;

            void Abort(
                std::span<Metadata::CSPtr const> metadataArray,
                std::uint32_t startingIndex,
                std::uint32_t count) noexcept;

            ktl::Awaitable<ktl::StatusCode> EndSettingCurrentStateAsync(
                std::span<Metadata::CSPtr const> metadataArray,
                ktl::CancellationToken const & cancellationToken) noexcept;

        public: // Multiple: Checkpoint operations
            ktl::StatusCode PrepareCheckpoint(
                std::span<Metadata::CSPtr const> metadataArray,
                FABRIC_SEQUENCE_NUMBER checkpointLSN) noexcept;

            ktl::Awaitable<ktl::StatusCode> PerformCheckpointAsync(
                std::span<Metadata::CSPtr const> metadataArray,
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> CompleteCheckpointAsync(
                std::span<Metadata::CSPtr const> metadataArray,
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> RecoverCheckpointAsync(
                std::span<Metadata::CSPtr const> metadataArray,
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> RestoreCheckpointAsync(
                std::span<Metadata::CSPtr const> metadataArray,
                std::span<KString::CSPtr const> backupDirectoryArray,
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> RemoveStateAsync(
                std::span<Metadata::CSPtr const> metadataArray,
                ktl::CancellationToken const & cancellationToken) noexcept;

        public: // Remove State Provider operations.
            ktl::Awaitable<ktl::StatusCode> PrepareForRemoveAsync(
                Metadata const & metadata,
                TxnReplicator::Transaction const & transaction,
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> RemoveStateAsync(
                Metadata const & metadata,
                ktl::CancellationToken const & cancellationToken) noexcept;

        private: // Checkpoint operations
            ktl::StatusCode PrepareCheckpoint(
                Metadata const & metadata,
                FABRIC_SEQUENCE_NUMBER checkpointLSN) noexcept;

            ktl::Awaitable<ktl::StatusCode> PerformCheckpointAsync(
                Metadata const & metadata,
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> CompleteCheckpointAsync(
                Metadata const & metadata,
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> RestoreCheckpointAsync(
                Metadata const & metadata,
                KString const & backupDirectory,
                ktl::CancellationToken const & cancellationToken) noexcept;

        private:
            NOFAIL ApiDispatcher(
                Data::Utilities::PartitionedReplicaId const & traceId,
                IStateProvider2Factory & stateProviderFactory) noexcept;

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
