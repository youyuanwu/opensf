/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    opensf.ktl.blockfile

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

export module opensf.ktl.blockfile;
import std;
export import opensf.ktl.buffers;
export import opensf.ktl.coroutines;

export class KBlockFile : public KObject<KBlockFile>, public KShared<KBlockFile> {

    friend class KShared<KBlockFile>;
    friend void ::_delete<KBlockFile>(KBlockFile*);

    protected:
        KBlockFile();
        KBlockFile(KBlockFile const&) = delete;
        KBlockFile& operator=(KBlockFile const&) = delete;
        virtual ~KBlockFile();

    public:
        static constexpr bool KIsSharedClassImp = true;
        using SPtr = KSharedPtr<KBlockFile>;
        using CSPtr = KSharedPtr<KBlockFile const>;

        //
        // Global tweaks to KBlockFile behavior.  These can be ignore by any implementation.
        //

        static bool NoScatterGather;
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
            eAvoidUseFileSystem         = 256,  // Legacy raw-device access; unsupported on Linux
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
            friend class KShared<TransferContext>;
            friend void ::_delete<TransferContext>(TransferContext*);

        protected:
            TransferContext();
            ~TransferContext() override;

        public:
            using SPtr = KSharedPtr<TransferContext>;
            using CSPtr = KSharedPtr<TransferContext const>;
        };

        class FlushContext : public KAsyncContextBase {
            friend class KShared<FlushContext>;
            friend void ::_delete<FlushContext>(FlushContext*);

        protected:
            FlushContext();
            ~FlushContext() override;

        public:
            using SPtr = KSharedPtr<FlushContext>;
            using CSPtr = KSharedPtr<FlushContext const>;
        };

        class TrimContext : public KAsyncContextBase {
            friend class KShared<TrimContext>;
            friend void ::_delete<TrimContext>(TrimContext*);

        protected:
            TrimContext();
            ~TrimContext() override;

        public:
            using SPtr = KSharedPtr<TrimContext>;
            using CSPtr = KSharedPtr<TrimContext const>;
        };

        class QueryAllocationsContext : public KAsyncContextBase {
            friend class KShared<QueryAllocationsContext>;
            friend void ::_delete<QueryAllocationsContext>(QueryAllocationsContext*);

        protected:
            QueryAllocationsContext();
            ~QueryAllocationsContext() override;

        public:
            using SPtr = KSharedPtr<QueryAllocationsContext>;
            using CSPtr = KSharedPtr<QueryAllocationsContext const>;
        };

        class SetSystemIoPriorityHintContext : public KAsyncContextBase {
            friend class KShared<SetSystemIoPriorityHintContext>;
            friend void ::_delete<SetSystemIoPriorityHintContext>(SetSystemIoPriorityHintContext*);

        protected:
            SetSystemIoPriorityHintContext();
            ~SetSystemIoPriorityHintContext() override;

        public:
            using SPtr = KSharedPtr<SetSystemIoPriorityHintContext>;
            using CSPtr = KSharedPtr<SetSystemIoPriorityHintContext const>;
        };

        class EndOfFileContext : public KAsyncContextBase {
            friend class KShared<EndOfFileContext>;
            friend void ::_delete<EndOfFileContext>(EndOfFileContext*);

        protected:
            EndOfFileContext();
            ~EndOfFileContext() override;

        public:
            using SPtr = KSharedPtr<EndOfFileContext>;
            using CSPtr = KSharedPtr<EndOfFileContext const>;
        };

        static ktl::StatusCode Create(
            /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
            /* [out] */ KBlockFile::SPtr& File, /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::Awaitable<ktl::StatusCode> CreateAsync(
            /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
            /* [out] */ KBlockFile::SPtr& File,
            /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::StatusCode Create(
            /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
            /* [in] */ CreateOptions Options,
            /* [out] */ KBlockFile::SPtr& File, /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::Awaitable<ktl::StatusCode> CreateAsync(
            /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
            /* [in] */ CreateOptions Options,
            /* [out] */ KBlockFile::SPtr& File,
            /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::StatusCode Create(
            /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
            /* [in] */ CreateOptions Options, /* [in] */ std::uint32_t QueueDepth,
            /* [out] */ KBlockFile::SPtr& File, /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::Awaitable<ktl::StatusCode> CreateAsync(
            /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
            /* [in] */ CreateOptions Options, /* [in] */ std::uint32_t QueueDepth,
            /* [out] */ KBlockFile::SPtr& File,
            /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::StatusCode CreateSparseFile(
            /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
            /* [out] */ KBlockFile::SPtr& File, /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::Awaitable<ktl::StatusCode> CreateSparseFileAsync(
            /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
            /* [out] */ KBlockFile::SPtr& File,
            /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::StatusCode CreateSparseFile(
            /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
            /* [in] */ CreateOptions Options,
            /* [out] */ KBlockFile::SPtr& File, /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::Awaitable<ktl::StatusCode> CreateSparseFileAsync(
            /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
            /* [in] */ CreateOptions Options,
            /* [out] */ KBlockFile::SPtr& File,
            /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::StatusCode CreateSparseFile(
            /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
            /* [in] */ CreateOptions Options, /* [in] */ std::uint32_t QueueDepth,
            /* [out] */ KBlockFile::SPtr& File, /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag = KTL_TAG_FILE);

        static ktl::Awaitable<ktl::StatusCode> CreateSparseFileAsync(
            /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
            /* [in] */ CreateOptions Options, /* [in] */ std::uint32_t QueueDepth,
            /* [out] */ KBlockFile::SPtr& File,
            /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag = KTL_TAG_FILE);

        virtual
        const wchar_t*
        GetFileName(
            ) = 0;

        virtual
        std::uint64_t
        QueryFileSize(
            ) = 0;

        virtual
        bool
        IsWriteThrough(
            ) = 0;

        virtual
        bool
        IsSparseFile(
            ) = 0;

        virtual
        ktl::StatusCode
        SetSparseFile(
            /* [in] */ bool IsSparseFile
            ) = 0;

        virtual
        KBlockFile::SystemIoPriorityHint
        GetSystemIoPriorityHint(
            ) = 0;

        virtual
        ktl::StatusCode
        SetFileSize(
            /* [in] */ std::uint64_t FileSize,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr
            ) = 0;

        virtual
        ktl::Awaitable<ktl::StatusCode>
        SetFileSizeAsync(
            /* [in] */ std::uint64_t FileSize,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr
        ) = 0;

        virtual
        ktl::StatusCode
        AllocateTransfer(
            /* [out] */ TransferContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_FILE
            ) = 0;

        virtual
        ktl::StatusCode
        Transfer(
            /* [in] */ IoPriority Priority,
            /* [in] */ TransferType Type,
            /* [in] */ std::uint64_t Offset,
            /* [in][byte_count(Length)] */ void* Buffer,
            /* [in] */ std::uint32_t Length,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ TransferContext* Async = nullptr
            ) = 0;

        virtual
        ktl::Awaitable<ktl::StatusCode>
        TransferAsync(
            /* [in] */ IoPriority Priority,
            /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
            /* [in] */ TransferType Type,
            /* [in] */ std::uint64_t Offset,
            /* [in][byte_count(Length)] */ void* Buffer,
            /* [in] */ std::uint32_t Length,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ TransferContext* Async = nullptr
            ) = 0;

        virtual
        ktl::StatusCode
        Transfer(
            /* [in] */ IoPriority Priority,
            /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
            /* [in] */ TransferType Type,
            /* [in] */ std::uint64_t Offset,
            /* [in][byte_count(Length)] */ void* Buffer,
            /* [in] */ std::uint32_t Length,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ TransferContext* Async = nullptr
            ) = 0;

        virtual
        ktl::Awaitable<ktl::StatusCode>
        TransferAsync(
            /* [in] */ IoPriority Priority,
            /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
            /* [in] */ TransferType Type,
            /* [in] */ std::uint64_t Offset,
            /* [in] */ KIoBuffer& IoBuffer,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ TransferContext* Async = nullptr
            ) = 0;

        virtual
        ktl::StatusCode
        Transfer(
            /* [in] */ IoPriority Priority,
            /* [in] */ TransferType Type,
            /* [in] */ std::uint64_t Offset,
            /* [in] */ KIoBuffer& IoBuffer,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ TransferContext* Async = nullptr
            ) = 0;

        virtual
        ktl::StatusCode
        Transfer(
            /* [in] */ IoPriority Priority,
            /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
            /* [in] */ TransferType Type,
            /* [in] */ std::uint64_t Offset,
            /* [in] */ KIoBuffer& IoBuffer,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ TransferContext* Async = nullptr
            ) = 0;

        virtual
        ktl::StatusCode
        Copy(
            /* [in] */ IoPriority Priority,
            /* [in] */ std::uint64_t SourceOffset,
            /* [in] */ std::uint64_t TargetOffset,
            /* [in][byte_count(Length)] */ void* Buffer,
            /* [in] */ std::uint32_t Length,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ TransferContext* Async = nullptr
            ) = 0;

        virtual
        ktl::StatusCode
        Copy(
            /* [in] */ IoPriority Priority,
            /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
            /* [in] */ std::uint64_t SourceOffset,
            /* [in] */ std::uint64_t TargetOffset,
            /* [in][byte_count(Length)] */ void* Buffer,
            /* [in] */ std::uint32_t Length,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ TransferContext* Async = nullptr
            ) = 0;

        virtual
        ktl::StatusCode
        Copy(
            /* [in] */ IoPriority Priority,
            /* [in] */ std::uint64_t SourceOffset,
            /* [in] */ std::uint64_t TargetOffset,
            /* [in] */ KIoBuffer& IoBuffer,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ TransferContext* Async = nullptr
            ) = 0;

        virtual
        ktl::StatusCode
        Copy(
            /* [in] */ IoPriority Priority,
            /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
            /* [in] */ std::uint64_t SourceOffset,
            /* [in] */ std::uint64_t TargetOffset,
            /* [in] */ KIoBuffer& IoBuffer,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ TransferContext* Async = nullptr
            ) = 0;

        virtual
        ktl::StatusCode
        AllocateFlush(
            /* [out] */ FlushContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_FILE
            ) = 0;

        virtual
        ktl::StatusCode
        Flush(
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ FlushContext* Async = nullptr
            ) = 0;

        virtual
        ktl::Awaitable<ktl::StatusCode>
        FlushAsync(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ FlushContext* Async = nullptr
            ) = 0;

        virtual
        ktl::StatusCode
        AllocateTrim(
            /* [out] */ TrimContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_FILE
            ) = 0;

        virtual
        ktl::StatusCode
        Trim(
            /* [in] */ std::uint64_t TrimFrom,
            /* [in] */ std::uint64_t TrimToPlusOne,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ TrimContext* Async = nullptr
            ) = 0;

        virtual
        ktl::Awaitable<ktl::StatusCode>
        TrimAsync(
            /* [in] */ std::uint64_t TrimFrom,
            /* [in] */ std::uint64_t TrimToPlusOne,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ TrimContext* Async = nullptr
        ) = 0;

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
            /* [out] */ QueryAllocationsContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_FILE
            ) = 0;

        virtual
        ktl::StatusCode
        QueryAllocations(
            /* [in] */ std::uint64_t QueryFrom,
            /* [in] */ std::uint64_t Length,
            /* [in][out] */ std::vector<AllocatedRange>& Results,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ QueryAllocationsContext* Async = nullptr
            ) = 0;

        virtual
        ktl::Awaitable<ktl::StatusCode>
        QueryAllocationsAsync(
            /* [in] */ std::uint64_t QueryFrom,
            /* [in] */ std::uint64_t Length,
            /* [in][out] */ std::vector<AllocatedRange>& Results,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ QueryAllocationsContext* Async = nullptr
            ) = 0;

        virtual
        ktl::StatusCode
        AllocateSetSystemIoPriorityHint(
            /* [out] */ SetSystemIoPriorityHintContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_FILE
            ) = 0;

        virtual
        ktl::StatusCode
        SetSystemIoPriorityHint(
            /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ SetSystemIoPriorityHintContext* Async = nullptr
            ) = 0;

        virtual
        ktl::StatusCode
        AllocateEndOfFileContext(
            /* [out] */ EndOfFileContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_FILE
            ) = 0;

        virtual
        ktl::StatusCode
        SetEndOfFile(
            /* [in] */ std::int64_t EndOfFile,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ EndOfFileContext* Async = nullptr
            ) = 0;

        virtual
        ktl::Awaitable<ktl::StatusCode>
        SetEndOfFileAsync(
            /* [in] */ std::int64_t EndOfFile,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ EndOfFileContext* Async = nullptr
            ) = 0;

        virtual
        ktl::StatusCode
        GetEndOfFile(
            /* [out] */ std::int64_t& EndOfFile,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ EndOfFileContext* Async = nullptr
            ) = 0;

        virtual
        ktl::Awaitable<ktl::StatusCode>
        GetEndOfFileAsync(
            /* [out] */ std::int64_t& EndOfFile,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ EndOfFileContext* Async = nullptr
            ) = 0;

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
            /* [in] */ std::uint32_t BackgroundQueueLength
            );
};
