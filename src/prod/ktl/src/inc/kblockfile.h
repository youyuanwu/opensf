/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    kblockfile.h

Abstract:

    This file defines a block file class, overalapped unbuffered IO.  The file is created with a strong, admin-only ACL.

    The file is always opened exclusively and always sets valid-data-length to the file size.  In this respect, this
    'KBlockFile' class has the same behavior as a raw volume and could be implemented as a raw volume.

Author:

    Norbert P. Kusters (norbertk) 9-Oct-2010

Environment:

    Kernel mode and User mode

Notes:

--*/

#include <string_view>
#include <vector>

class KBlockFile : public KObject<KBlockFile>, public KShared<KBlockFile> {

    K_FORCE_SHARED_WITH_INHERITANCE(KBlockFile);

    public:

        //
        // Global tweaks to KBlockFile behavior.  These can be ignore by any implementation.
        //

        static std::uint8_t NoScatterGather;
        static std::int32_t DisableDiskIo;

        //
        // KBlockFile constants and types.
        //

        static const std::uint32_t BlockSize = 0x1000; // 4 KB

        static const std::uint32_t DefaultQueueDepth = 256;
        
        enum CreateDisposition { eCreateNew, eCreateAlways, eOpenExisting, eOpenAlways, eTruncateExisting };

        //
        // These are bit flags corresponding to the equivalent flags
        // used for the CreateFile api
        //
        // eNoIntermediateBuffering - FILE_NO_INTERMEDIATE_BUFFERING
        // eSequentialAccess - FILE_SEQUENTIAL_ONLY
        // eRandomAccess - FILE_RANDOM_ACCESS
        //
        enum CreateOptions
        { 
            eNoIntermediateBuffering    = 1,    // Only supported for sparse files
            eSequentialAccess           = 2,    // Only supported for sparse files
            eRandomAccess               = 4,    // Only supported for sparse files
            eShareRead                  = 8,
            eShareWrite                 = 16,
            eShareDelete                = 32,
            eInheritFileSecurity        = 64,   // Security descriptor is inherited from parent
            eAlwaysUseFileSystem        = 128,  // IO is only done via file system apis
            eAvoidUseFileSystem         = 256,  // File may not be readable via file system apis
            eReadOnly                   = 512   // File will only be read
        };

        enum IoPriority { eForeground, eBackground };

        enum TransferType { eRead, eWrite };

		//
		// Default frequency to report file operations statistics
		//
		static const std::uint32_t DefaultReportFrequency = 60 * 1000;   // Every minute
		
        //
        // NOTE: These values must match that of IO_PRIORITY_HINT
        //
        enum SystemIoPriorityHint { eNotDefined = -1, eCritical = 4, eHigh = 3, eNormal = 2, eLow = 1, eVeryLow = 0 };

        class TransferContext : public KAsyncContextBase {
            K_FORCE_SHARED_WITH_INHERITANCE(TransferContext);
        };

        class FlushContext : public KAsyncContextBase {
            K_FORCE_SHARED_WITH_INHERITANCE(FlushContext);
        };

        class TrimContext : public KAsyncContextBase {
            K_FORCE_SHARED_WITH_INHERITANCE(TrimContext);
        };

        class QueryAllocationsContext : public KAsyncContextBase {
            K_FORCE_SHARED_WITH_INHERITANCE(QueryAllocationsContext);
        };

        class SetSystemIoPriorityHintContext : public KAsyncContextBase {
            K_FORCE_SHARED_WITH_INHERITANCE(SetSystemIoPriorityHintContext);
        };

        class EndOfFileContext : public KAsyncContextBase {
            K_FORCE_SHARED_WITH_INHERITANCE(EndOfFileContext);
        };

        static ktl::StatusCode Create(
            std::wstring_view FileName, std::uint8_t IsWriteThrough, CreateDisposition Disposition,
            KBlockFile::SPtr& File, KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* ParentAsync, KAllocator& Allocator, std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::Awaitable<ktl::StatusCode> CreateAsync(
            std::wstring_view FileName, std::uint8_t IsWriteThrough, CreateDisposition Disposition,
            KBlockFile::SPtr& File,
            KAsyncContextBase* ParentAsync, KAllocator& Allocator, std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::StatusCode Create(
            std::wstring_view FileName, std::uint8_t IsWriteThrough, CreateDisposition Disposition,
            CreateOptions Options,
            KBlockFile::SPtr& File, KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* ParentAsync, KAllocator& Allocator, std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::Awaitable<ktl::StatusCode> CreateAsync(
            std::wstring_view FileName, std::uint8_t IsWriteThrough, CreateDisposition Disposition,
            CreateOptions Options,
            KBlockFile::SPtr& File,
            KAsyncContextBase* ParentAsync, KAllocator& Allocator, std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::StatusCode Create(
            std::wstring_view FileName, std::uint8_t IsWriteThrough, CreateDisposition Disposition,
            CreateOptions Options, std::uint32_t QueueDepth,
            KBlockFile::SPtr& File, KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* ParentAsync, KAllocator& Allocator, std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::Awaitable<ktl::StatusCode> CreateAsync(
            std::wstring_view FileName, std::uint8_t IsWriteThrough, CreateDisposition Disposition,
            CreateOptions Options, std::uint32_t QueueDepth,
            KBlockFile::SPtr& File,
            KAsyncContextBase* ParentAsync, KAllocator& Allocator, std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::StatusCode CreateSparseFile(
            std::wstring_view FileName, std::uint8_t IsWriteThrough, CreateDisposition Disposition,
            KBlockFile::SPtr& File, KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* ParentAsync, KAllocator& Allocator, std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::Awaitable<ktl::StatusCode> CreateSparseFileAsync(
            std::wstring_view FileName, std::uint8_t IsWriteThrough, CreateDisposition Disposition,
            KBlockFile::SPtr& File,
            KAsyncContextBase* ParentAsync, KAllocator& Allocator, std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::StatusCode CreateSparseFile(
            std::wstring_view FileName, std::uint8_t IsWriteThrough, CreateDisposition Disposition,
            CreateOptions Options,
            KBlockFile::SPtr& File, KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* ParentAsync, KAllocator& Allocator, std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::Awaitable<ktl::StatusCode> CreateSparseFileAsync(
            std::wstring_view FileName, std::uint8_t IsWriteThrough, CreateDisposition Disposition,
            CreateOptions Options,
            KBlockFile::SPtr& File,
            KAsyncContextBase* ParentAsync, KAllocator& Allocator, std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::StatusCode CreateSparseFile(
            std::wstring_view FileName, std::uint8_t IsWriteThrough, CreateDisposition Disposition,
            CreateOptions Options, std::uint32_t QueueDepth,
            KBlockFile::SPtr& File, KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* ParentAsync, KAllocator& Allocator, std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::Awaitable<ktl::StatusCode> CreateSparseFileAsync(
            std::wstring_view FileName, std::uint8_t IsWriteThrough, CreateDisposition Disposition,
            CreateOptions Options, std::uint32_t QueueDepth,
            KBlockFile::SPtr& File,
            KAsyncContextBase* ParentAsync, KAllocator& Allocator, std::uint32_t AllocationTag = KTL_TAG_FILE);

        virtual
        const wchar_t*
        GetFileName(
            ) = 0;

        virtual
        std::uint64_t
        QueryFileSize(
            ) = 0;

        virtual
        void
        QueryFileHandle(
            void*& Handle
            ) = 0;

        virtual
        std::uint8_t
        IsWriteThrough(
            ) = 0;

        virtual
        std::uint8_t
        IsSparseFile(
            ) = 0;

        virtual
        ktl::StatusCode
        SetSparseFile(
            std::uint8_t IsSparseFile
            ) = 0;

        virtual
        KBlockFile::SystemIoPriorityHint
        GetSystemIoPriorityHint(
            ) = 0;

        virtual
        ktl::StatusCode
        SetFileSize(
            std::uint64_t FileSize,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL
            ) = 0;

#if defined(K_UseResumable)
        virtual
        ktl::Awaitable<ktl::StatusCode>
        SetFileSizeAsync(
            std::uint64_t FileSize,
            KAsyncContextBase* const ParentAsync = NULL
        ) = 0;
#endif

        virtual
        ktl::StatusCode
        AllocateTransfer(
            TransferContext::SPtr& Async,
            std::uint32_t AllocationTag = KTL_TAG_FILE
            ) = 0;

        virtual
        ktl::StatusCode
        Transfer(
            IoPriority Priority,
            TransferType Type,
            std::uint64_t Offset,
            /* Length bytes */ void* Buffer,
            std::uint32_t Length,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            TransferContext* Async = NULL
            ) = 0;

#if defined(K_UseResumable)
        virtual
        ktl::Awaitable<ktl::StatusCode>
        TransferAsync(
            IoPriority Priority,
            KBlockFile::SystemIoPriorityHint IoPriorityHint,
            TransferType Type,
            std::uint64_t Offset,
            /* Length bytes */ void* Buffer,
            std::uint32_t Length,
            KAsyncContextBase* const ParentAsync = NULL,
            TransferContext* Async = NULL
            ) = 0;
#endif

        virtual
        ktl::StatusCode
        Transfer(
            IoPriority Priority,
            KBlockFile::SystemIoPriorityHint IoPriorityHint,
            TransferType Type,
            std::uint64_t Offset,
            /* Length bytes */ void* Buffer,
            std::uint32_t Length,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            TransferContext* Async = NULL
            ) = 0;

#if defined(K_UseResumable)
        virtual
        ktl::Awaitable<ktl::StatusCode>
        TransferAsync(
            IoPriority Priority,
            KBlockFile::SystemIoPriorityHint IoPriorityHint,
            TransferType Type,
            std::uint64_t Offset,
            KIoBuffer& IoBuffer,
            KAsyncContextBase* const ParentAsync = NULL,
            TransferContext* Async = NULL
            ) = 0;
#endif

        virtual
        ktl::StatusCode
        Transfer(
            IoPriority Priority,
            TransferType Type,
            std::uint64_t Offset,
            KIoBuffer& IoBuffer,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            TransferContext* Async = NULL
            ) = 0;

        virtual
        ktl::StatusCode
        Transfer(
            IoPriority Priority,
            KBlockFile::SystemIoPriorityHint IoPriorityHint,
            TransferType Type,
            std::uint64_t Offset,
            KIoBuffer& IoBuffer,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            TransferContext* Async = NULL
            ) = 0;

        virtual
        ktl::StatusCode
        Copy(
            IoPriority Priority,
            std::uint64_t SourceOffset,
            std::uint64_t TargetOffset,
            /* Length bytes */ void* Buffer,
            std::uint32_t Length,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            TransferContext* Async = NULL
            ) = 0;

        virtual
        ktl::StatusCode
        Copy(
            IoPriority Priority,
            KBlockFile::SystemIoPriorityHint IoPriorityHint,
            std::uint64_t SourceOffset,
            std::uint64_t TargetOffset,
            /* Length bytes */ void* Buffer,
            std::uint32_t Length,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            TransferContext* Async = NULL
            ) = 0;

        virtual
        ktl::StatusCode
        Copy(
            IoPriority Priority,
            std::uint64_t SourceOffset,
            std::uint64_t TargetOffset,
            KIoBuffer& IoBuffer,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            TransferContext* Async = NULL
            ) = 0;

        virtual
        ktl::StatusCode
        Copy(
            IoPriority Priority,
            KBlockFile::SystemIoPriorityHint IoPriorityHint,
            std::uint64_t SourceOffset,
            std::uint64_t TargetOffset,
            KIoBuffer& IoBuffer,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            TransferContext* Async = NULL
            ) = 0;

        virtual
        ktl::StatusCode
        AllocateFlush(
            FlushContext::SPtr& Async,
            std::uint32_t AllocationTag = KTL_TAG_FILE
            ) = 0;

        virtual
        ktl::StatusCode
        Flush(
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            FlushContext* Async = NULL
            ) = 0;

#if defined(K_UseResumable)
        virtual
        ktl::Awaitable<ktl::StatusCode>
        FlushAsync(
            KAsyncContextBase* const ParentAsync = NULL,
            FlushContext* Async = NULL
            ) = 0;
#endif

        virtual
        ktl::StatusCode
        AllocateTrim(
            TrimContext::SPtr& Async,
            std::uint32_t AllocationTag = KTL_TAG_FILE
            ) = 0;

        virtual
        ktl::StatusCode
        Trim(
            std::uint64_t TrimFrom,
            std::uint64_t TrimToPlusOne,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            TrimContext* Async = NULL
            ) = 0;

#if defined(K_UseResumable)
        virtual
        ktl::Awaitable<ktl::StatusCode>
        TrimAsync(
            std::uint64_t TrimFrom,
            std::uint64_t TrimToPlusOne,
            KAsyncContextBase* const ParentAsync = NULL,
            TrimContext* Async = NULL
        ) = 0;
#endif

        //
        // This describes the range of space that contains allocations
        // within a sparse file
        //
        struct AllocatedRange
        {
            std::uint64_t Offset;
            std::uint64_t Length;
        };

        virtual
        ktl::StatusCode
        AllocateQueryAllocations(
            QueryAllocationsContext::SPtr& Async,
            std::uint32_t AllocationTag = KTL_TAG_FILE
            ) = 0;

        virtual
        ktl::StatusCode
        QueryAllocations(
            std::uint64_t QueryFrom,
            std::uint64_t Length,
            std::vector<AllocatedRange>& Results,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            QueryAllocationsContext* Async = NULL
            ) = 0;

#if defined(K_UseResumable)
        virtual
        ktl::Awaitable<ktl::StatusCode>
        QueryAllocationsAsync(
            std::uint64_t QueryFrom,
            std::uint64_t Length,
            std::vector<AllocatedRange>& Results,
            KAsyncContextBase* const ParentAsync = NULL,
            QueryAllocationsContext* Async = NULL
            ) = 0;
#endif
        
        virtual
        ktl::StatusCode
        AllocateSetSystemIoPriorityHint(
            SetSystemIoPriorityHintContext::SPtr& Async,
            std::uint32_t AllocationTag = KTL_TAG_FILE
            ) = 0;

        virtual
        ktl::StatusCode
        SetSystemIoPriorityHint(
            KBlockFile::SystemIoPriorityHint IoPriorityHint,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            SetSystemIoPriorityHintContext* Async = NULL
            ) = 0;

        virtual
        ktl::StatusCode
        AllocateEndOfFileContext(
            EndOfFileContext::SPtr& Async,
            std::uint32_t AllocationTag = KTL_TAG_FILE
            ) = 0;

        virtual
        ktl::StatusCode
        SetEndOfFile(
            std::int64_t EndOfFile,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            EndOfFileContext* Async = NULL
            ) = 0;

#if defined(K_UseResumable)
        virtual
        ktl::Awaitable<ktl::StatusCode>
        SetEndOfFileAsync(
            std::int64_t EndOfFile,
            KAsyncContextBase* const ParentAsync = NULL,
            EndOfFileContext* Async = NULL
            ) = 0;
#endif

        virtual
        ktl::StatusCode
        GetEndOfFile(
            std::int64_t& EndOfFile,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            EndOfFileContext* Async = NULL
            ) = 0;

#if defined(K_UseResumable)
        virtual
        ktl::Awaitable<ktl::StatusCode>
        GetEndOfFileAsync(
            std::int64_t& EndOfFile,
            KAsyncContextBase* const ParentAsync = NULL,
            EndOfFileContext* Async = NULL
            ) = 0;
#endif

        virtual
        void
        CancelAll(
            ) = 0;

        virtual
        void
        Close(
            ) = 0;

        virtual
        void
        SetBackgroundQueueLength(
            std::uint32_t BackgroundQueueLength
            );
};
