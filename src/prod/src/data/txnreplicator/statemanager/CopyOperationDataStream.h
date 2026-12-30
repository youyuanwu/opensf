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
        /// <summary>
        /// Collection of named operation data
        /// </summary>
        class CopyOperationDataStream final
            : public TxnReplicator::OperationDataStream
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::SM>
        {
            K_FORCE_SHARED(CopyOperationDataStream)

            K_SHARED_INTERFACE_IMP(IDisposable)

        public:
            static ktl::StatusCode Create(
                /* [in] */ Utilities::PartitionedReplicaId const & traceType,
                /* [in] */ std::span<SerializableMetadata::CSPtr const> state,
                /* [in] */ FABRIC_REPLICA_ID targetReplicaId,
                /* [in] */ SerializationMode::Enum serailizationMode,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result);

        public:
            ktl::Awaitable<ktl::StatusCode> GetNextAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ Utilities::OperationData::CSPtr & result) noexcept override;

        public:
            void Dispose() override;

        private:
            CopyOperationDataStream(
                /* [in] */ Utilities::PartitionedReplicaId const & traceType,
                /* [in] */ std::span<SerializableMetadata::CSPtr const> state,
                /* [in] */ FABRIC_REPLICA_ID targetReplicaId,
                /* [in] */ SerializationMode::Enum serailizationMode);

        private:
            FABRIC_REPLICA_ID const targetReplicaId_;

            // Operation data enumerator.
            OperationDataEnumerator::SPtr const checkpointOperationDataEnumerator_;

        private:
            /// <summary>
            /// Flag that is used to detect redundant calls to dispose.
            /// </summary>
            bool isDisposed_ = false;

            /// <summary>
            /// Current wire format version.
            /// </summary>
            int version_ = 1;

            std::uint32_t currentIndex_ = 0;
        };
    }
}
