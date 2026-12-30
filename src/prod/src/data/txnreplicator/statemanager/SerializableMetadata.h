// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace StateManager 
    {
        // Metadata present state provider state.
        // SerializableMetadata is used for checkpoint files and copy state.
        class SerializableMetadata final :
            public KObject<SerializableMetadata>,
            public KShared<SerializableMetadata>
        {
            K_FORCE_SHARED(SerializableMetadata)

        public:
            // Name and typeString can not be null, thus we use copy by referance here. However initializationParameters can be null, use pointer
            // For type less than 8 bytes, use copy by value
            static ktl::StatusCode Create(
                /* [in] */ KUri const & name,
                /* [in] */ KString const & typeString,
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ std::int64_t parentStateProviderId,
                /* [in] */ FABRIC_SEQUENCE_NUMBER createLSN,
                /* [in] */ FABRIC_SEQUENCE_NUMBER deleteLSN,
                /* [in] */ MetadataMode::Enum metadataMode,
                /* [in] */ KAllocator & allocator,
                /* [in][optional] */ Utilities::OperationData const * const initializationParameters,
                /* [out] */ CSPtr & result) noexcept;

            static ktl::StatusCode Create(
                /* [in] */ Metadata const & metadata,
                /* [in] */ KAllocator & allocator,
                /* [out] */ CSPtr & result) noexcept;

        public:
            // All property get with const keyword, making sure can't change member variables
            // We promise the object will not be changed, but don't care whether the pointer is changed or not
            __declspec(property(get = get_Name)) KUri::CSPtr Name;
            KUri::CSPtr SerializableMetadata::get_Name() const;

            __declspec(property(get = get_TypeString)) KString::CSPtr TypeString;
            KString::CSPtr SerializableMetadata::get_TypeString() const;

            __declspec(property(get = get_InitializationParameters)) Utilities::OperationData::CSPtr InitializationParameters;
            Utilities::OperationData::CSPtr SerializableMetadata::get_InitializationParameters() const;

            __declspec(property(get = get_StateProviderId)) std::int64_t StateProviderId;
            std::int64_t SerializableMetadata::get_StateProviderId() const;

            __declspec(property(get = get_ParentStateProviderId)) std::int64_t ParentStateProviderId;
            std::int64_t SerializableMetadata::get_ParentStateProviderId() const;

            __declspec(property(get = get_CreateLSN)) FABRIC_SEQUENCE_NUMBER CreateLSN;
            FABRIC_SEQUENCE_NUMBER SerializableMetadata::get_CreateLSN() const;

            __declspec(property(get = get_DeleteLSN)) FABRIC_SEQUENCE_NUMBER DeleteLSN;
            FABRIC_SEQUENCE_NUMBER SerializableMetadata::get_DeleteLSN() const;

            __declspec(property(get = get_MetadataMode)) MetadataMode::Enum MetadataMode;
            MetadataMode::Enum SerializableMetadata::get_MetadataMode() const;

        private: // Constructor
            SerializableMetadata(
                /* [in] */ KUri const & name,
                /* [in] */ KString const & typeString,
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ std::int64_t parentStateProviderId,
                /* [in] */ FABRIC_SEQUENCE_NUMBER createLSN,
                /* [in] */ FABRIC_SEQUENCE_NUMBER deleteLSN,
                /* [in] */ MetadataMode::Enum metadataMode,
                /* [in][optional] */ Utilities::OperationData const * const initializationParameters) noexcept;

        private: 
            // For SerializableMetadata, all members are initialized in the constructor and will not be changed later, so set all members to const
            // Order of member variables should be the same as order of initializers
            const KUri::CSPtr name_;
            const KString::CSPtr typeString_;
            const std::int64_t stateProviderId_;
            const std::int64_t parentStateProviderId_;
            const FABRIC_SEQUENCE_NUMBER createLSN_;
            const FABRIC_SEQUENCE_NUMBER deleteLSN_;
            const MetadataMode::Enum metadataMode_;
            const Utilities::OperationData::CSPtr initializationParameters_;
        };
    }
}
