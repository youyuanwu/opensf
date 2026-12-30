// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace StateManager
    {
        class SerializableMetadataEnumerator:
            public IEnumerator<SerializableMetadata::CSPtr>
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::SM>
        {
            K_FORCE_SHARED(SerializableMetadataEnumerator)

        public:
            static ktl::StatusCode Create(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ KBuffer const & readBuffer,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result);

            SerializableMetadata::CSPtr Current() override;

            bool MoveNext() override;

        private:
            NOFAIL SerializableMetadataEnumerator(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ KBuffer const & readBuffer);

        private:
            Utilities::BinaryReader itemReader_;
            const std::uint32_t endPos_;
        };
    }
}
