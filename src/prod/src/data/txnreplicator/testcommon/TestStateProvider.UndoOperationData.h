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
                Data::Utilities::PartitionedReplicaId const & traceId,
                KString const & value,
                FABRIC_SEQUENCE_NUMBER lsn,
                KAllocator & allocator,
                CSPtr & result);

            // Creates an UndoOperationData::SPtr by deserializing the OperationData from LoggingReplicator.
            // Used in the OUT path.
            [[nodiscard]] static ktl::StatusCode Create(
                Data::Utilities::PartitionedReplicaId const & traceId,
                Data::Utilities::OperationData const * const operationData,
                KAllocator & allocator,
                TestStateProvider::UndoOperationData::CSPtr & result);

        public:
            __declspec(property(get = get_Value)) KString::CSPtr Value;
            KString::CSPtr get_Value() const;

            __declspec(property(get = get_Version)) FABRIC_SEQUENCE_NUMBER Version;
            FABRIC_SEQUENCE_NUMBER get_Version() const;

        private:
            [[nodiscard]] static ktl::StatusCode Deserialize(
                Data::Utilities::PartitionedReplicaId const & traceId,
                OperationData const * const operationData,
                KAllocator & allocator,
                KString::SPtr & value,
                FABRIC_SEQUENCE_NUMBER & version) noexcept;

        private: // Constructor
            FAILABLE UndoOperationData(
                Data::Utilities::PartitionedReplicaId const & traceId,
                KString const & value,
                FABRIC_SEQUENCE_NUMBER lsn,
                bool serializeData) noexcept;

        private:
            [[nodiscard]] ktl::StatusCode Serialize() noexcept;

        private:
            KString::CSPtr value_;
            FABRIC_SEQUENCE_NUMBER version_;
        };
    }
}
