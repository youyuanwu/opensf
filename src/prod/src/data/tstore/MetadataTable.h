// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data 
{
    namespace TStore
    {
        // todo: incomplete class, more work required.
        class MetadataTable : 
            public KObject<MetadataTable>,
            public KShared<MetadataTable>
        {
            K_FORCE_SHARED(MetadataTable)

        public:
            typedef KDelegate<std::uint32_t(const std::uint32_t & key)> HashFunctionType;

            static bool Test_IsCheckpointLSNExpected;

            static ktl::StatusCode
                Create(
                    /* [in] */ KAllocator& allocator,
                    /* [out] */ MetadataTable::SPtr& result,
                    /* [in] */ std::int64_t checkpointLSN = -1);

            __declspec(property(get = get_CheckpointLSN, put = set_CheckpointLSN)) std::int64_t CheckpointLSN;
            std::int64_t get_CheckpointLSN() const
            {
                return checkpointLSN_;
            }

            void set_CheckpointLSN(std::int64_t value)
            {
                if (Test_IsCheckpointLSNExpected)
                {
                    ASSERT_IFNOT(value >= 0, "CheckpointLSN must be positive.");
                }

                checkpointLSN_ = value;
            }

            __declspec(property(get = get_MetadataFileSize, put = set_MetadataFileSize)) std::uint64_t MetadataFileSize;
            std::uint64_t get_MetadataFileSize() const
            {
                return metadataFileSize_;
            }

            void set_MetadataFileSize(/* [in] */ std::uint64_t value)
            {
                metadataFileSize_ = value;
            }

            __declspec(property(get = get_Table, put = set_Table)) IDictionary<std::uint32_t, FileMetadata::SPtr>::SPtr Table;
            IDictionary<std::uint32_t, FileMetadata::SPtr>::SPtr get_Table()
            {
                return tableSPtr_;
            }

            void set_Table(IDictionary<std::uint32_t, FileMetadata::SPtr>& value)
            {
               tableSPtr_ = &value;
            }

            ktl::Awaitable<void> CloseAsync();
            void AddReference();
            bool TryAddReference();
            ktl::Awaitable<void> ReleaseReferenceAsync();
            void TestMarkAsClosed();

        private:

           MetadataTable(
              /* [in] */ std::uint32_t size,
              /* [in] */ std::int64_t checkpointLSN,
              /* [in] */ HashFunctionType func);

            std::int64_t checkpointLSN_;
            bool isClosed_;
            std::atomic<std::int64_t> referenceCount_;
            std::uint64_t metadataFileSize_;

            IDictionary<std::uint32_t, FileMetadata::SPtr>::SPtr tableSPtr_;
        };
    }
}
