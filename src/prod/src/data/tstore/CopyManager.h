// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define COPY_MANAGER_TAG 'cpMG'

namespace Data
{
    namespace TStore
    {
        class CopyManager
            : public KObject<CopyManager>
            , public KShared<CopyManager>
            , public ICopyManager
        {
            K_FORCE_SHARED(CopyManager)
            K_SHARED_INTERFACE_IMP(ICopyManager)

        public:
            static ktl::StatusCode Create(
                /* [in] */ KStringView const & directory,
                /* [in] */ StoreTraceComponent & traceComponent,
                /* [in] */ KAllocator & allocator,
                /* [in] */ StorePerformanceCountersSPtr & perfCounters,
                /* [out] */ SPtr & result);

            ktl::Awaitable<void> AddCopyDataAsync(/* [in] */ OperationData const & data) override;

             __declspec(property(get = get_MetadataTable)) MetadataTable::SPtr MetadataTableSPtr;
             MetadataTable::SPtr get_MetadataTable()
             {
                 return metadataTableSPtr_;
             }

             __declspec(property(get = get_IsCopyCompleted)) bool IsCopyCompleted;
             bool get_IsCopyCompleted() override
             {
                 return copyCompleted_;
             }

             ktl::Awaitable<void> CloseAsync() override;

            static const std::uint32_t CopyProtocolVersion = 1;
            static const std::uint32_t InvalidCopyProtocolVersion = 0;

        private:
            ktl::Awaitable<std::uint32_t> ProcessCopyOperationAsync(/* [in] */ KStringView const & directory, /* [in] */ KBuffer & data);
            ktl::Awaitable<void> ProcessVersionCopyOperationAsync(/* [in] */ KStringView const & directory, /* [in] */ KBuffer & data);
            ktl::Awaitable<void> ProcessMetadataTableCopyOperationAsync(/* [in] */ KStringView const & directory, /* [in] */ KBuffer & data);
            ktl::Awaitable<void> ProcessStartKeyFileCopyOperationAsync(/* [in] */ KStringView const & directory, /* [in] */ KBuffer & data);
            ktl::Awaitable<void> ProcessWriteKeyFileCopyOperationAsync(/* [in] */ KStringView const & directory, /* [in] */ KBuffer & data);
            ktl::Awaitable<void> ProcessEndKeyFileCopyOperationAsync(/* [in] */ KStringView const & directory, /* [in] */ KBuffer & data);
            ktl::Awaitable<void> ProcessStartValueFileCopyOperationAsync(/* [in] */ KStringView const & directory, /* [in] */ KBuffer & data);
            ktl::Awaitable<void> ProcessWriteValueFileCopyOperationAsync(/* [in] */ KStringView const & directory, /* [in] */ KBuffer & data);
            ktl::Awaitable<void> ProcessEndValueFileCopyOperationAsync(/* [in] */ KStringView const & directory, /* [in] */ KBuffer & data);
            ktl::Awaitable<void> ProcessCompleteCopyOperationAsync(/* [in] */ KStringView const & directory);

            KString::SPtr CombinePaths(/* [in] */ KStringView const & directory, /* [in] */ KStringView const & file);
            ktl::Awaitable<KBlockFile::SPtr> OpenFileAsync(/* [in] */ KStringView const & filename);
            static std::uint32_t GetULONG32(/* [in] */ KBuffer & buffer, /* [in] */ std::uint32_t offsetBytes);
            void TraceException(/* [in] */ KStringView const & methodName, /* [in] */ ktl::Exception const & exception);

            CopyManager(
                /* [in] */ KStringView const & directory,
                /* [in] */ StoreTraceComponent & traceComponent,
                /* [in] */ StorePerformanceCountersSPtr & perfCounters);

            bool copyCompleted_;
            KString::SPtr workDirectorySPtr_;
            KString::SPtr currentCopyFileNameSPtr_;
            KBlockFile::SPtr currentCopyFileSPtr_;
            ktl::io::KFileStream::SPtr currentCopyFileStreamSPtr_;
            std::uint32_t copyProtocolVersion_;
            std::uint32_t fileCount_;
            MetadataTable::SPtr metadataTableSPtr_;
            StoreTraceComponent::SPtr traceComponent_;
            CopyPerformanceCounterWriter perfCounterWriter_;
        };
    }
}
