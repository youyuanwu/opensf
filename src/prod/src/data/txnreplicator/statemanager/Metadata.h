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
        /// Metadata class is the class that encapsulate all information about a state provider being managed by State Manager.
        /// </summary>
        class Metadata final : 
            public KObject<Metadata>, 
            public KShared<Metadata>
        {
            K_FORCE_SHARED(Metadata)

        public:
            static ktl::StatusCode Create(
                KUri const & name,
                KString const & typeString,
                TxnReplicator::IStateProvider2 & stateProvider,
                Data::Utilities::OperationData const * const initializationParameters,
                std::int64_t stateProviderId,
                std::int64_t parentId,
                MetadataMode::Enum metadataMode,
                bool transientCreate,
                KAllocator & allocator,
                SPtr & result) noexcept;

            static ktl::StatusCode Create(
                KUri const & name,
                KString const & typeString,
                TxnReplicator::IStateProvider2 & stateProvider,
                Data::Utilities::OperationData const * const initializationParameters,
                std::int64_t stateProviderId,
                std::int64_t parentId,
                FABRIC_SEQUENCE_NUMBER createLSN,
                FABRIC_SEQUENCE_NUMBER deleteLSN,
                MetadataMode::Enum metadataMode,
                bool transientCreate,
                KAllocator & allocator,
                SPtr & result) noexcept;

            static ktl::StatusCode Create(
                KUri const & name,
                KString const & typeString,
                TxnReplicator::IStateProvider2 & stateProvider,
                Data::Utilities::OperationData const * const initializationParameters,
                std::int64_t stateProviderId,
                std::int64_t parentId,
                FABRIC_SEQUENCE_NUMBER createLSN,
                FABRIC_SEQUENCE_NUMBER deleteLSN,
                MetadataMode::Enum metadataMode,
                bool transientCreate,
                KAllocator & allocator,
                CSPtr & result) noexcept;

            static ktl::StatusCode Create(
                SerializableMetadata const & metadata,
                TxnReplicator::IStateProvider2 & stateProvider,
                bool transientCreate,
                KAllocator & allocator,
                SPtr & result) noexcept;

            __declspec(property(get = get_Name)) KUri::CSPtr Name;
            KUri::CSPtr Metadata::get_Name() const;

            __declspec(property(get = get_TypeString)) KString::CSPtr TypeString;
            KString::CSPtr Metadata::get_TypeString() const;

            __declspec(property(get = get_StateProvider)) TxnReplicator::IStateProvider2::SPtr StateProvider;
            TxnReplicator::IStateProvider2::SPtr Metadata::get_StateProvider() const;

            __declspec(property(get = get_InitializationParameters)) Data::Utilities::OperationData::CSPtr InitializationParameters;
            Data::Utilities::OperationData::CSPtr Metadata::get_InitializationParameters() const;

            __declspec(property(get = get_StateProviderId)) std::int64_t StateProviderId;
            std::int64_t Metadata::get_StateProviderId() const;

            __declspec(property(get = get_TransactionId, put = put_TransactionId)) std::int64_t TransactionId;
            std::int64_t Metadata::get_TransactionId() const;
            void Metadata::put_TransactionId(std::int64_t value);

            __declspec(property(get = get_ParentId)) std::int64_t ParentId;
            std::int64_t Metadata::get_ParentId() const;

            __declspec(property(get = get_CreateLSN, put = put_CreateLSN)) FABRIC_SEQUENCE_NUMBER CreateLSN;
            FABRIC_SEQUENCE_NUMBER Metadata::get_CreateLSN() const;
            void Metadata::put_CreateLSN(FABRIC_SEQUENCE_NUMBER value);

            __declspec(property(get = get_DeleteLSN, put = put_DeleteLSN)) FABRIC_SEQUENCE_NUMBER DeleteLSN;
            FABRIC_SEQUENCE_NUMBER Metadata::get_DeleteLSN() const;
            void Metadata::put_DeleteLSN(FABRIC_SEQUENCE_NUMBER deleteLSN);

            __declspec(property(get = get_MetadataMode, put = put_MetadataMode)) MetadataMode::Enum MetadataMode;
            MetadataMode::Enum  Metadata::get_MetadataMode() const;
            void Metadata::put_MetadataMode(MetadataMode::Enum metadataMode);

            __declspec(property(get = get_TransientCreate, put = put_TransientCreate)) bool TransientCreate;
            bool Metadata::get_TransientCreate() const;
            void Metadata::put_TransientCreate(bool value);

            __declspec(property(get = get_TransientDelete, put = put_TransientDelete)) bool TransientDelete;
            bool Metadata::get_TransientDelete() const;
            void Metadata::put_TransientDelete(bool value);

            // Following are not ported because they are currently not being used in the existing code.
            // They were constructs for feature: "Do not checkpoint a state provider that has not seen any operations"
            // void SetCheckpointFlag();
            // bool ShouldCheckpointAndResetIfNecessary();

        private: // Constructor.
            NOFAIL Metadata(
                KUri const & name,
                KString const & typeString,
                TxnReplicator::IStateProvider2 & stateProvider,
                Data::Utilities::OperationData const * const initializationParameters,
                std::int64_t stateProviderId,
                std::int64_t parentId,
                FABRIC_SEQUENCE_NUMBER createLSN,
                FABRIC_SEQUENCE_NUMBER deleteLSN,
                MetadataMode::Enum metadataMode,
                bool transientCreate) noexcept;

        private: // Constant members
            const KUri::CSPtr name_;
            const KString::CSPtr typeString_;
            const TxnReplicator::IStateProvider2::SPtr stateProvider_;
            const Data::Utilities::OperationData::CSPtr initializationParameters_;
            const std::int64_t stateProviderId_;
            const std::int64_t parentId_;

        private: // Constructor initialized but not const.
            MetadataMode::Enum metadataMode_;

        private: // Members that are not constant.
            std::int64_t transactionId_ = Constants::InvalidTransactionId;
            FABRIC_SEQUENCE_NUMBER createLSN_ = FABRIC_INVALID_SEQUENCE_NUMBER;
            FABRIC_SEQUENCE_NUMBER deleteLSN_ = FABRIC_INVALID_SEQUENCE_NUMBER;
            bool transientCreate_ = false;
            bool transientDelete_ = false;
        };
    }
}
