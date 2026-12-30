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
        /// MetadataOperationData for StateManager operations like Add and Remove State Provider.
        /// </summary>
        /// <dataformat>
        /// OperationData:      [Header]...[n]
        /// Header:             [BufferCount | StateProvideId | StateProviderName | ApplyType]
        /// </dataformat>
        class MetadataOperationData final
            : public Utilities::OperationData
        {
            K_FORCE_SHARED(MetadataOperationData);

        public:
            /// <summary>
            /// Creates an MetadataOperationData::SPtr from inputs.
            /// Used in the IN path.
            /// </summary>
            static ktl::StatusCode Create(
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ KUri const & stateProviderName,
                /* [in] */ ApplyType::Enum applyType,
                /* [in] */ KAllocator & allocator,
                /* [out] */ CSPtr & result);

            /// <summary>
            /// Creates an MetadataOperationData::SPtr by deserializing the OperationData from LoggingReplicator.
            /// Used in the OUT path.
            /// </summary>
            static ktl::StatusCode Create(
                /* [in] */ KAllocator & allocator,
                /* [in][optional] */ OperationData const * const operationData,
                /* [out] */ CSPtr & result);

        public:
            __declspec(property(get = get_StateProviderId)) std::int64_t StateProviderId;
            std::int64_t get_StateProviderId() const;

            __declspec(property(get = get_StateProviderName))  KUri::CSPtr StateProviderName;
            KUri::CSPtr get_StateProviderName() const;

            __declspec(property(get = get_ApplyType)) ApplyType::Enum ApplyType;
            ApplyType::Enum get_ApplyType() const;

        private: // Static header reader
            static void Deserialize(
                /* [in] */ KAllocator & allocator,
                /* [in][optional] */ OperationData const * const operationData,
                /* [out] */ std::uint32_t & bufferCount,
                /* [out] */ std::int64_t & stateProviderId,
                /* [out] */ KUri::SPtr & stateProviderName,
                /* [out] */ ApplyType::Enum & applyType);

        private:
            void Serialize();

        private:
            NOFAIL MetadataOperationData(
                /* [in] */ std::uint32_t headerBufferCount,
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ KUri const & stateProviderName,
                /* [in] */ ApplyType::Enum applyType,
                /* [in] */ bool primeOperationData);

        private:
            static const std::uint32_t WriteBufferCount;

        private:
            std::uint32_t bufferCount_;
            std::int64_t stateProviderId_;
            KUri::CSPtr stateProviderNameSPtr_;
            ApplyType::Enum applyType_;
        };
    }
}
