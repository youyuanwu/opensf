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
        /// Named Operation Data encapsulates multiplexing information to indicate which 
        /// component a given operation data belongs to : SM or SP2.
        /// </summary>
        /// <remarks>
        /// NamedOperationData is used in copy and replication.
        /// </remarks>
        /// <dataformat>
        /// NATIVE:
        ///                     |UserOperationData||Context             |
        /// OperationData:      [0].............[n][HvX]...[Hv1][Header0]
        /// HeaderVersion0:     [ContextOperationDataCount|UserOperationDataCount|StateProviderID]
        ///                     [ULONG32                  |ULONG32               |LONG64         ]
        ///                     = 4 + 4 + 8 = 16 bytes
        /// Max number of context header segments:  4,294,967,295
        /// Max number of user segments:            4,294,967,295
        /// Version one header segment count:       1.
        /// Value add of this format is version-ability.
        /// </dataformat>
        /// <dataformat>
        /// MANAGED: 
        ///                     |UserOperationData||Context|
        /// OperationData:      [0].............[n][Header ]
        /// Header:             [Version|StateProviderID|IsStateProviderDataNull]
        ///                     [LONG32 |LONG64         |bool                   ]
        ///                     = 4 + 8 + 1 = 13 bytes
        /// Possible Version Number Range:          [1, 1]
        /// Max number of context header segments:  1
        /// Max number of user segments:            Not limited by protocol (2,147,483,647)
        /// </dataformat>
        /// <devnote>
        /// We use size of Header0 to determine whether the operation is formatted as managed or native.
        /// </devnote>
        class NamedOperationData final 
            : public Utilities::OperationData
        {
            K_FORCE_SHARED(NamedOperationData)

        public: // static Creators.
            /// <summary>
            /// Creates an NamedOperationData::SPtr from inputs.
            /// Used in the IN path.
            /// </summary>
            static ktl::StatusCode Create(
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ SerializationMode::Enum serailizationMode,
                /* [in] */ KAllocator & allocator,
                /* [in][optional] */ OperationData const * const userOperationData,
                /* [out] */ CSPtr & result) noexcept;

            /// <summary>
            /// Creates an NamedOperationData::SPtr by de-serializing the OperationData from LoggingReplicator.
            /// Used in the OUT path.
            /// </summary>
            static ktl::StatusCode Create(
                /* [in] */ KAllocator & allocator,
                /* [in][optional] */ Utilities::OperationData const * const operationData,
                /* [out] */ CSPtr & result) noexcept;

        public: // Properties
            __declspec(property(get = get_StateProviderId)) std::int64_t StateProviderId;
            std::int64_t get_StateProviderId() const noexcept;

            __declspec(property(get = get_UserOperationData)) OperationData::CSPtr UserOperationDataCSPtr;
            OperationData::CSPtr get_UserOperationData() const noexcept;

        private: // Static header reader
            static ktl::StatusCode DeserializeContext(
                /* [in][optional] */ Utilities::OperationData const * const operationData,
                /* [in] */ KAllocator & allocator,
                /* [out] */ std::uint32_t & metadataOperationDataCount,
                /* [out] */ std::int64_t & stateProviderId,
                /* [out] */ OperationData::CSPtr & userOperationData) noexcept;

            static ktl::StatusCode DeserializeNativeContext(
                /* [in][optional] */ Utilities::OperationData const & operationData,
                /* [in] */ KAllocator & allocator,
                /* [out] */ std::uint32_t & metadataOperationDataCount,
                /* [out] */ std::int64_t & stateProviderId,
                /* [out] */ OperationData::CSPtr & userOperationData) noexcept;

            static ktl::StatusCode DeserializeManagedContext(
                /* [in][optional] */ Utilities::OperationData const & operationData,
                /* [in] */ KAllocator & allocator,
                /* [out] */ std::uint32_t & metadataOperationDataCount,
                /* [out] */ std::int64_t & stateProviderId,
                /* [out] */ OperationData::CSPtr & userOperationData) noexcept;

        private:
            ktl::StatusCode Serialize(
                /* [in] */ SerializationMode::Enum mode) noexcept;

            ktl::StatusCode CreateNativeContext(
                /* [out] */ OperationData::CSPtr & result) noexcept;
            
            // Managed Header for backwards compatibility.
            ktl::StatusCode CreateManagedContext(
                /* [out] */ OperationData::CSPtr & result) noexcept;

        private: // Constructor
            /// <summary>
            /// Initializes a new instance of the <see cref="NamedOperationData"/> class.
            /// </summary>
            FAILABLE NamedOperationData(
                /* [in] */ std::uint32_t metadataCount,
                /* [in] */ std::int64_t stateProviderId,
                /* [in][optional] */ Utilities::OperationData const * const userOperationData) noexcept;

            /// <summary>
            /// Initializes a new instance of the <see cref="NamedOperationData"/> class.
            /// </summary>
            FAILABLE NamedOperationData(
                /* [in] */ std::uint32_t metadataCount,
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ SerializationMode::Enum mode,
                /* [in][optional] */ Utilities::OperationData const * const userOperationData) noexcept;

        private: // Statics
            static const std::int32_t NullUserOperationData;
            static const std::uint32_t NativeContextHeaderSize;
            static const std::uint32_t ManagedContextHeaderSize;
            static const std::int32_t ManagedVersion;
            static const std::uint32_t CurrentWriteMetadataOperationDataCount;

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
