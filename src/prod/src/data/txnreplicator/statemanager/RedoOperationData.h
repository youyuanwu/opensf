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
        /// RedoOperationData for StateManager operations like Add and Remove State Provider.
        /// </summary>
        /// <dataformat>
        /// Managed:
        /// OperationData:      [TypeName | BufferSize + Buffer | ParentStateProviderId]
        ///                     [String   | LONG32     + byte*  | LONG64]
        ///
        /// Native
        /// OperationData:      [Header][...][initializationParameters]
        /// Header:             [TypeName | BufferCount | ParentStateProviderId]
        ///                     [String   | LONG32      | LONG64]
        /// InitializationParameters: [Buffer0][Buffer1][...][BufferN]
        ///
        /// Note: The different between Managed code and Native code are the initialization parameter part.
        /// For the managed code, it will write the size of buffer then the actual byte array, if the initialization parameter
        /// is null, write -1. So for managed, the possible value are -1, 0, 1, 2...MAXLONG32. However, for the native, BufferCount
        /// is positive number(because include the header), to write the value, we take a complement of the origin size. So the possible 
        /// value for native is -2, -3...MINLONG32.
        /// In this way, after we read in the BufferCount, we can distinguish between managed and native format.
        /// </dataformat>
        class RedoOperationData final
            : public Utilities::OperationData
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::SM>
        {
            K_FORCE_SHARED(RedoOperationData);

        public:
            /// <summary>
            /// Creates an RedoOperationData::SPtr from inputs.
            /// Used in the IN path.
            /// </summary>
            static ktl::StatusCode Create(
                Utilities::PartitionedReplicaId const & traceId,
                KString const & typeName,
                OperationData const * const initializationParameters,
                std::int64_t parentStateProviderId,
                SerializationMode::Enum serailizationMode,
                KAllocator & allocator,
                CSPtr & result);

            /// <summary>
            /// Creates an RedoOperationData::SPtr by deserializing the OperationData from LoggingReplicator.
            /// Used in the OUT path.
            /// </summary>
            static ktl::StatusCode Create(
                Utilities::PartitionedReplicaId const & traceId,
                KAllocator & allocator,
                OperationData const * const operationData,
                CSPtr & result);

        public:
            __declspec(property(get = get_TypeName)) KString::CSPtr TypeName;
            KString::CSPtr get_TypeName() const;

            __declspec(property(get = get_InitParams)) OperationData::CSPtr InitializationParameters;
            OperationData::CSPtr get_InitParams() const;

            __declspec(property(get = get_ParentId)) std::int64_t ParentId;
            std::int64_t get_ParentId() const;

        private: // Static header reader
            static ktl::StatusCode Deserialize(
                Utilities::PartitionedReplicaId const & traceId,
                KAllocator & allocator,
                OperationData const * const operationData,
                std::int32_t & bufferCount,
                KString::SPtr & typeName,
                OperationData::CSPtr & initializationParameters,
                std::int64_t & parentId) noexcept;

            static ktl::StatusCode DeserializeNativeOperation(
                Utilities::PartitionedReplicaId const & traceId,
                Utilities::BinaryReader & reader,
                KAllocator & allocator,
                OperationData const * const operationData,
                std::int32_t & bufferCount,
                OperationData::CSPtr & initializationParameters,
                std::int64_t & parentId) noexcept;

            static ktl::StatusCode DeserializeManagedOperation(
                Utilities::PartitionedReplicaId const & traceId,
                Utilities::BinaryReader & reader,
                KAllocator & allocator,
                std::int32_t & bufferCount,
                OperationData::CSPtr & initializationParameters,
                std::int64_t & parentId) noexcept;

        private: // Serialization methods.
            ktl::StatusCode Serialize(
                SerializationMode::Enum serailizationMode) noexcept;
            ktl::StatusCode SerializeNativeOperation() noexcept;
            ktl::StatusCode SerializeManagedOperation() noexcept;

        private: // Constructor
            FAILABLE RedoOperationData(
                Utilities::PartitionedReplicaId const & traceId,
                std::int32_t headerBufferCount,
                KString const & typeName,
                std::int64_t parentStateProviderId,
                SerializationMode::Enum serailizationMode,
                OperationData const * const initializationParameters) noexcept;

            FAILABLE RedoOperationData(
                Utilities::PartitionedReplicaId const & traceId,
                std::int32_t headerBufferCount,
                KString const & typeName,
                std::int64_t parentStateProviderId,
                OperationData const * const initializationParameters) noexcept;

        private:
            std::int32_t bufferCountIncludeHeader_;
            KString::CSPtr typeNameSPtr_;
            OperationData::CSPtr initializationParametersCSPtr_;
            std::int64_t parentStateProviderId_;
        };
    }
}
