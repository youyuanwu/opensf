// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LogRecordLib
    {
        //
        // The copy metadata.
        //
        class CopyHeader final
            : public KObject<CopyHeader>
            , public KShared<CopyHeader>
        {
            K_FORCE_SHARED(CopyHeader)

        public:
            static CopyHeader::SPtr Create(
                /* [in] */ std::uint32_t version,
                /* [in] */ CopyStage::Enum copyStage,
                /* [in] */ std::int64_t primaryReplicaId,
                /* [in] */ KAllocator & allocator);
            
            static CopyHeader::SPtr Deserialize(
                /* [in] */ Utilities::OperationData const & operationData,
                /* [in] */ KAllocator & allocator);
            
            static KBuffer::SPtr Serialize(
                /* [in] */ CopyHeader const & copyHeader,
                /* [in] */ KAllocator & allocator);

            __declspec(property(get = get_Version)) std::uint32_t Version;
            std::uint32_t get_Version() const
            {
                return version_;
            }

            __declspec(property(get = get_CopyStage)) CopyStage::Enum CopyStageValue;
            CopyStage::Enum get_CopyStage() const
            {
                return copyStage_;
            }

            __declspec(property(get = get_PrimaryReplicaId)) std::int64_t PrimaryReplicaId;
            std::int64_t get_PrimaryReplicaId() const
            {
                return primaryReplicaId_;
            }

        private:
            // Initializes a new instance of the CopyHeader class.
            CopyHeader(
                /* [in] */ std::uint32_t version,
                /* [in] */ CopyStage::Enum copyStage,
                /* [in] */ std::int64_t primaryReplicaId);

            // The version.
            std::uint32_t version_;

            // The copy stage.
            CopyStage::Enum copyStage_;

            // The primary replica id.
            std::int64_t primaryReplicaId_;
        };
    }
}
