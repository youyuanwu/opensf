// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace StateManager
    {
        /// <summary>
        /// Collection of named operation data
        /// </summary>
        class NamedOperationDataStream final
            : public TxnReplicator::OperationDataStream
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::SM>
        {
            K_FORCE_SHARED(NamedOperationDataStream)

            K_SHARED_INTERFACE_IMP(IDisposable)

        public:
            static ktl::StatusCode Create(
                /* [in] */ Utilities::PartitionedReplicaId const & traceType,
                /* [in] */ SerializationMode::Enum serializationMode,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result) noexcept;

        public:
            void Add(
                /* [in] */ StateProviderIdentifier stateProviderInfo,
                /* [in] */ OperationDataStream & operationDataStream);

        public:
            ktl::Awaitable<ktl::StatusCode> GetNextAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ Utilities::OperationData::CSPtr & result) noexcept override;

        public:
            void Dispose() override;

        private:
            struct StateProviderDataStream
            {
                StateProviderIdentifier Info;
                OperationDataStream::SPtr OperationDataStream;

                StateProviderDataStream() :
                    Info(),
                    OperationDataStream(nullptr)
                {
                }

                StateProviderDataStream(
                    /* [in] */ StateProviderIdentifier info,
                    /* [in] */ TxnReplicator::OperationDataStream & operationDataStream):
                    Info(info),
                    OperationDataStream(&operationDataStream)
                {
                }

                StateProviderDataStream& operator=(StateProviderDataStream const & other)
                {
                    if (&other == this)
                    {
                        return *this;
                    }

                    Info = other.Info;
                    OperationDataStream = other.OperationDataStream;

                    return *this;
                }
            };

        private:
            NamedOperationDataStream(
                /* [in] */ Utilities::PartitionedReplicaId const & traceType,
                /* [in] */ SerializationMode::Enum serializationMode);

        private:
            SerializationMode::Enum const serializationMode_;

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

        private:
            /// <summary>
            /// Collection of operation data.
            /// </summary>
            KArray<StateProviderDataStream> operationDataStreamCollection_;
        };
    }
}
