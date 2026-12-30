// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    namespace TestCommon
    {
        class TestStateProvider::UndoOperationData final
            : public Data::Utilities::OperationData
            , public Data::Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::TestSession>
        {
            K_FORCE_SHARED(UndoOperationData);

        public: // Static creators
            // Creates an UndoOperationData::CSPtr from intputs.
            // Used in the IN path.
            [[nodiscard]] static ktl::StatusCode Create(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ KString const & value,
                /* [in] */ FABRIC_SEQUENCE_NUMBER lsn,
                /* [in] */ KAllocator & allocator,
                /* [out] */ CSPtr & result);

            // Creates an UndoOperationData::SPtr by deserializing the OperationData from LoggingReplicator.
            // Used in the OUT path.
            [[nodiscard]] static ktl::StatusCode Create(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ Data::Utilities::OperationData const * const operationData,
                /* [in] */ KAllocator & allocator,
                /* [out] */ TestStateProvider::UndoOperationData::CSPtr & result);

        public:
            __declspec(property(get = get_Value)) KString::CSPtr Value;
            KString::CSPtr get_Value() const;

            __declspec(property(get = get_Version)) FABRIC_SEQUENCE_NUMBER Version;
            FABRIC_SEQUENCE_NUMBER get_Version() const;

        private:
            [[nodiscard]] static ktl::StatusCode Deserialize(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ OperationData const * const operationData,
                /* [in] */ KAllocator & allocator,
                /* [out] */ KString::SPtr & value,
                /* [out] */ FABRIC_SEQUENCE_NUMBER & version) noexcept;

        private: // Constructor
            FAILABLE UndoOperationData(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ KString const & value,
                /* [in] */ FABRIC_SEQUENCE_NUMBER lsn,
                /* [in] */ bool serializeData) noexcept;

        private:
            [[nodiscard]] ktl::StatusCode Serialize() noexcept;

        private:
            KString::CSPtr value_;
            FABRIC_SEQUENCE_NUMBER version_;
        };
    }
}
