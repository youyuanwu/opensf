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
        /// CopyNamedOperationData encapsulates multiplexing information to indicate which 
        /// component a given operation data belongs to : SM or SP2.
        /// </summary>
        /// <remarks>
        /// NamedOperationData is used in copy.
        /// </remarks>
        /// <dataformat>
        /// NATIVE:
        ///                     |UserOperationData||Context             |
        /// OperationData:      [HeaderVersion0][HeaderVersion1]...[HeaderVersionX][0].............[n]
        /// HeaderVersion0:     [HeaderOperationDataCount|StateProviderID]
        ///                     [ULONG32                 |LONG64         ]
        ///                     = 4 + 8 = 12 bytes
        /// Max number of context header segments:  4,294,967,295
        /// Max number of user segments:            4,294,967,295
        /// Version one header segment count:       1.
        /// Value add of this format is version-ability.
        /// </dataformat>
        /// <dataformat>
        /// MANAGED: 
        ///                     |UserOperationData||Context|
        /// OperationData:      [H0: Version][H1: StateProviderID][0].............[n]
        /// Header:             [Version][StateProviderID]
        ///                     [LONG32 ][LONG64         ]
        ///                     = 4 + 8 = 12 bytes
        /// Possible Version Number Range:          [1, 1]
        /// Max number of context header segments:  1
        /// Max number of user segments:            Not limited by protocol (2,147,483,647)
        /// </dataformat>
        /// <devnote>
        /// We use size of Header0 to determine whether the operation is formatted as managed or native.
        /// </devnote>
        class CopyNamedOperationData final 
            : public Utilities::OperationData
        {
            K_FORCE_SHARED(CopyNamedOperationData)

        public: // static Creators.
            // Creates an CopyNamedOperationData::SPtr from inputs.
            // Used in the IN path.
            static ktl::StatusCode Create(
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ SerializationMode::Enum serailizationMode,
                /* [in] */ KAllocator & allocator,
                /* [in] */ OperationData const & userOperationData,
                /* [out] */ CSPtr & result) noexcept;

            // Creates an CopyNamedOperationData::SPtr by de-serializing the OperationData from LoggingReplicator.
            // Used in the OUT path.
            static ktl::StatusCode Create(
                /* [in] */ KAllocator & allocator,
                /* [in] */ Utilities::OperationData const & inputOperationData,
                /* [out] */ CSPtr & result) noexcept;

        public: // Properties
            __declspec(property(get = get_StateProviderId)) std::int64_t StateProviderId;
            std::int64_t get_StateProviderId() const noexcept;

            __declspec(property(get = get_UserOperationData)) OperationData::CSPtr UserOperationDataCSPtr;
            OperationData::CSPtr get_UserOperationData() const noexcept;

        private: // Static header reader
            static ktl::StatusCode DeserializeContext(
                /* [in] */ Utilities::OperationData const & operationData,
                /* [in] */ KAllocator & allocator,
                /* [out] */ std::uint32_t & metadataOperationDataCount,
                /* [out] */ std::int64_t & stateProviderId,
                /* [out] */ OperationData::CSPtr & userOperationData) noexcept;

            static ktl::StatusCode DeserializeNativeContext(
                /* [in] */ Utilities::OperationData const & operationData,
                /* [in] */ KAllocator & allocator,
                /* [out] */ std::uint32_t & metadataOperationDataCount,
                /* [out] */ std::int64_t & stateProviderId,
                /* [out] */ OperationData::CSPtr & userOperationData) noexcept;

            static ktl::StatusCode DeserializeManagedContext(
                /* [in] */ Utilities::OperationData const & operationData,
                /* [in] */ KAllocator & allocator,
                /* [out] */ std::uint32_t & metadataOperationDataCount,
                /* [out] */ std::int64_t & stateProviderId,
                /* [out] */ OperationData::CSPtr & userOperationData) noexcept;

        private:
            ktl::StatusCode Serialize(
                /* [in] */ SerializationMode::Enum mode) noexcept;

            ktl::StatusCode CreateNativeContext() noexcept;

            // Managed Header for backwards compatibility.
            ktl::StatusCode CreateManagedContext() noexcept;

        private: // Constructor
            // Constructor for read path (deserialization)
            FAILABLE CopyNamedOperationData(
                /* [in] */ std::uint32_t metadataCount,
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ Utilities::OperationData const & inputOperationData) noexcept;

            // Constructor for write path (serialization)
            FAILABLE CopyNamedOperationData(
                /* [in] */ std::uint32_t metadataCount,
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ SerializationMode::Enum mode,
                /* [in] */ Utilities::OperationData const & userOperationData) noexcept;

        private: // Statics
            static const std::uint32_t NativeContextHeaderSize;
            static const std::uint32_t CurrentWriteMetadataOperationDataCount;
            static const std::uint32_t NativeHeaderCount;

            static const std::int32_t ManagedVersion;
            static const std::int32_t ManagedVersionBufferSize;
            static const std::int32_t ManagedStateProviderBufferSize;
            static const std::uint32_t ManagedHeaderCount;

        private: // Member variables
            // Number of operationData used as metadata.
            // Since this number can only increase, this number is also used as version number.
            std::uint32_t const metadataCount_;

            // State Provider ID that the operation data belongs to.
            std::int64_t const stateProviderId_;

            // Operation data of the SP2 or SM.
            Utilities::OperationData::CSPtr userOperationDataCSPtr_;
        };
    }
}
