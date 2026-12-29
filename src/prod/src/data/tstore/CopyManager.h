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
                KStringView const & directory,
                StoreTraceComponent & traceComponent,
                KAllocator & allocator,
                StorePerformanceCountersSPtr & perfCounters,
                SPtr & result);

            ktl::Awaitable<void> AddCopyDataAsync(OperationData const & data) override;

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
            ktl::Awaitable<std::uint32_t> ProcessCopyOperationAsync(KStringView const & directory, KBuffer & data);
            ktl::Awaitable<void> ProcessVersionCopyOperationAsync(KStringView const & directory, KBuffer & data);
            ktl::Awaitable<void> ProcessMetadataTableCopyOperationAsync(KStringView const & directory, KBuffer & data);
            ktl::Awaitable<void> ProcessStartKeyFileCopyOperationAsync(KStringView const & directory, KBuffer & data);
            ktl::Awaitable<void> ProcessWriteKeyFileCopyOperationAsync(KStringView const & directory, KBuffer & data);
            ktl::Awaitable<void> ProcessEndKeyFileCopyOperationAsync(KStringView const & directory, KBuffer & data);
            ktl::Awaitable<void> ProcessStartValueFileCopyOperationAsync(KStringView const & directory, KBuffer & data);
            ktl::Awaitable<void> ProcessWriteValueFileCopyOperationAsync(KStringView const & directory, KBuffer & data);
            ktl::Awaitable<void> ProcessEndValueFileCopyOperationAsync(KStringView const & directory, KBuffer & data);
            ktl::Awaitable<void> ProcessCompleteCopyOperationAsync(KStringView const & directory);

            KString::SPtr CombinePaths(KStringView const & directory, KStringView const & file);
            ktl::Awaitable<KBlockFile::SPtr> OpenFileAsync(KStringView const & filename);
            static std::uint32_t GetULONG32(KBuffer & buffer, std::uint32_t offsetBytes);
            void TraceException(KStringView const & methodName, ktl::Exception const & exception);

            CopyManager(
                KStringView const & directory,
                StoreTraceComponent & traceComponent,
                StorePerformanceCountersSPtr & perfCounters);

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
