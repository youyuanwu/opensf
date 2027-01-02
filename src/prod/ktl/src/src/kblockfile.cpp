/*++

Module Name:

    kblockfile.cpp

Abstract:

    This file contains the user mode implementation of a KBlockFile object.

Author:

    Norbert P. Kusters (norbertk) 28-Sep-2010

Environment:

    User mode

Notes:

Revision History:

--*/

module opensf.ktl.blockfile;
import std;
import opensf.ktl.file_backend;
import opensf.ktl.instrumentation;
import opensf.ktl.trace;
import opensf.os.system;

using namespace ktl;

// The physical logger tests declare these counters outside the module.
extern "C++" {
    std::int64_t g_BlockFileNumBytesReceived = 0;
    std::int64_t g_BlockFileNumBytesSent = 0;
}
bool KBlockFile::NoScatterGather = false;
std::int32_t KBlockFile::DisableDiskIo = false;

class KBlockFileStandard final : public KBlockFile {

    friend void ::_delete<KBlockFileStandard>(KBlockFileStandard*);
    KBlockFileStandard();
    ~KBlockFileStandard() override;

    public:
        using SPtr = KSharedPtr<KBlockFileStandard>;
        using CSPtr = KSharedPtr<KBlockFileStandard const>;

        struct OpenParameters {
            CreateDisposition Disposition;
            CreateOptions Options;
            std::uint32_t QueueDepth;
            std::uint32_t AllocationTag;
            bool WriteThrough;
            bool Sparse;
        };

        // Metadata calls can block. Keep them off the Asio and dedicated KTL workers.
        template<class Base>
        class MetadataContext : public Base, public KThreadPool::WorkItem {
            void OnStart() final
            {
                this->GetThisKtlSystem().DefaultSystemThreadPool().QueueWorkItem(*this);
            }

            void OnReuse() override { _File.Reset(); }
            friend class KBlockFileStandard;

        protected:
            KBlockFileStandard::SPtr _File;
        };

        class CreateContext final : public MetadataContext<KAsyncContextBase> {
            using SPtr = KSharedPtr<CreateContext>;
            friend void ::_delete<CreateContext>(CreateContext*);
            ~CreateContext() override;
            friend class KBlockFileStandard;

            CreateContext(std::wstring&& name, OpenParameters parameters, KBlockFile::SPtr& result)
                : _Name(std::move(name)), _Parameters(parameters), _Result(result) {}
            void Execute() override;

            std::wstring _Name;
            OpenParameters _Parameters;
            KBlockFile::SPtr& _Result;
        };

        class SetFileSizeContext final : public MetadataContext<KAsyncContextBase> {
            using SPtr = KSharedPtr<SetFileSizeContext>;
            friend void ::_delete<SetFileSizeContext>(SetFileSizeContext*);
            SetFileSizeContext();
            ~SetFileSizeContext() override;
            friend class KBlockFileStandard;
            void Execute() override;
            std::uint64_t _FileSize = 0;
        };

        class SetSystemIoPriorityHintStandard final : public SetSystemIoPriorityHintContext {
            using SPtr = KSharedPtr<SetSystemIoPriorityHintStandard>;
            friend void ::_delete<SetSystemIoPriorityHintStandard>(SetSystemIoPriorityHintStandard*);
            SetSystemIoPriorityHintStandard();
            ~SetSystemIoPriorityHintStandard() override;
            friend class KBlockFileStandard;
            void OnStart() override { Complete(ktl::status::not_supported); }
            void OnReuse() override { _File.Reset(); }
            KBlockFileStandard::SPtr _File;
        };
        
        class EndOfFileStandard final : public MetadataContext<EndOfFileContext> {
            using SPtr = KSharedPtr<EndOfFileStandard>;
            friend void ::_delete<EndOfFileStandard>(EndOfFileStandard*);
            EndOfFileStandard();
            ~EndOfFileStandard() override;
            friend class KBlockFileStandard;
            void Execute() override;
            std::int64_t _Size = 0;
            std::int64_t* _Result = nullptr;
        };

        class TransferStandard final : public TransferContext {

            using SPtr = KSharedPtr<TransferStandard>;
            friend void ::_delete<TransferStandard>(TransferStandard*);
            TransferStandard();
            ~TransferStandard() override;

            void OnStart() override;
            void OnCancel() override;
            void OnReuse() override;
            ktl::StatusCode CheckAlignment() const;

            friend class KBlockFileStandard;

            KListEntry ListEntry;
            KBlockFileStandard::SPtr _File;
            IoPriority _Priority = eBackground;
            TransferType _TransferType = eRead;
            bool _IsCopy = false;
            bool _InQueue = false;
            std::uint64_t _Offset = 0;
            std::uint64_t _TargetOffset = 0;
            void* _Buffer = nullptr;
            std::uint32_t _Length = 0;
            KIoBuffer::SPtr _IoBuffer;
            std::uint32_t _RefCount = 0;
            ktl::StatusCode _Status = ktl::status::success;

            KInstrumentedOperation _InstrumentedOperation;
        };

        class FlushStandard final : public FlushContext {

            using SPtr = KSharedPtr<FlushStandard>;
            friend void ::_delete<FlushStandard>(FlushStandard*);
            FlushStandard();
            ~FlushStandard() override;

            void OnStart() override;
            void OnReuse() override { _File.Reset(); }

            friend class KBlockFileStandard;
            KBlockFileStandard::SPtr _File;
        };

        class TrimStandard final : public MetadataContext<TrimContext> {
            using SPtr = KSharedPtr<TrimStandard>;
            friend void ::_delete<TrimStandard>(TrimStandard*);
            TrimStandard();
            ~TrimStandard() override;
            friend class KBlockFileStandard;
            void Execute() override;
            std::uint64_t _TrimFrom = 0;
            std::uint64_t _TrimToPlusOne = 0;
        };

        class QueryAllocationsStandard final : public MetadataContext<QueryAllocationsContext> {
            using SPtr = KSharedPtr<QueryAllocationsStandard>;
            friend void ::_delete<QueryAllocationsStandard>(QueryAllocationsStandard*);
            QueryAllocationsStandard();
            ~QueryAllocationsStandard() override;
            friend class KBlockFileStandard;
            void Execute() override;
            std::uint64_t _QueryFrom = 0;
            std::uint64_t _Length = 0;
            std::vector<AllocatedRange>* _Results = nullptr;
        };

        const wchar_t*
        GetFileName(
            ) override;

        std::uint64_t
        QueryFileSize(
            ) override;

        bool
        IsWriteThrough(
            ) override;

        bool
        IsSparseFile(
            ) override;

        ktl::StatusCode
        SetSparseFile(
            /* [in] */ bool IsSparseFile
            ) override;
        
        static ktl::StatusCode StartCreate(std::wstring_view name, OpenParameters parameters,
            KBlockFile::SPtr& result, KAsyncContextBase::CompletionCallback completion,
            KAsyncContextBase* parent, KAllocator& allocator);
        static ktl::Awaitable<ktl::StatusCode> StartCreateAsync(std::wstring_view name, OpenParameters parameters,
            KBlockFile::SPtr& result, KAsyncContextBase* parent, KAllocator& allocator);

        SystemIoPriorityHint GetSystemIoPriorityHint() override { return eNotDefined; }
        
        ktl::StatusCode
        AllocateSetSystemIoPriorityHint(
            /* [out] */ SetSystemIoPriorityHintContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag
            ) override;

        ktl::StatusCode
        SetSystemIoPriorityHint(
            /* [in] */ SystemIoPriorityHint IoPriorityHint,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ SetSystemIoPriorityHintContext* Async = nullptr
            ) override;

        ktl::StatusCode
        AllocateEndOfFileContext(
            /* [out] */ EndOfFileContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_FILE
            ) override ;

        ktl::StatusCode
        SetEndOfFile(
            /* [in] */ std::int64_t EndOfFile,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ EndOfFileContext* Async = nullptr
            ) override ;

        Awaitable<ktl::StatusCode>
        SetEndOfFileAsync(
            /* [in] */ std::int64_t EndOfFile,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ EndOfFileContext* Async = nullptr
            ) override;

        ktl::StatusCode
        GetEndOfFile(
            /* [out] */ std::int64_t& EndOfFile,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ EndOfFileContext* Async = nullptr
            ) override ;

        Awaitable<ktl::StatusCode>
        GetEndOfFileAsync(
            /* [out] */ std::int64_t& EndOfFile,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ EndOfFileContext* Async = nullptr
            ) override;

        ktl::StatusCode
        SetFileSize(
            /* [in] */ std::uint64_t FileSize,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync
            ) override;

        Awaitable<ktl::StatusCode>
        SetFileSizeAsync(
            /* [in] */ std::uint64_t FileSize,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync
            ) override;

        ktl::StatusCode
        AllocateTransfer(
            /* [out] */ TransferContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag
            ) override;

        ktl::StatusCode
        Transfer(
            /* [in] */ IoPriority Priority,
            /* [in] */ TransferType Type,
            /* [in] */ std::uint64_t Offset,
            /* [in][byte_count(Length)] */ void* Buffer,
            /* [in] */ std::uint32_t Length,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ TransferContext* Async
            ) override;

        Awaitable<ktl::StatusCode>
        TransferAsync(
            /* [in] */ IoPriority Priority,
            /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
            /* [in] */ TransferType Type,
            /* [in] */ std::uint64_t Offset,
            /* [in] */ KIoBuffer& IoBuffer,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ TransferContext* Async
        ) override;

        ktl::StatusCode
        Transfer(
            /* [in] */ IoPriority Priority,
            /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
            /* [in] */ TransferType Type,
            /* [in] */ std::uint64_t Offset,
            /* [in][byte_count(Length)] */ void* Buffer,
            /* [in] */ std::uint32_t Length,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ TransferContext* Async
            ) override;

        Awaitable<ktl::StatusCode>
        TransferAsync(
            /* [in] */ IoPriority Priority,
            /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
            /* [in] */ TransferType Type,
            /* [in] */ std::uint64_t Offset,
            /* [in][byte_count(Length)] */ void* Buffer,
            /* [in] */ std::uint32_t Length,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ TransferContext* Async
        ) override;
        
        ktl::StatusCode
        Transfer(
            /* [in] */ IoPriority Priority,
            /* [in] */ TransferType Type,
            /* [in] */ std::uint64_t Offset,
            /* [in] */ KIoBuffer& IoBuffer,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ TransferContext* Async
            ) override;

        ktl::StatusCode
        Transfer(
            /* [in] */ IoPriority Priority,
            /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
            /* [in] */ TransferType Type,
            /* [in] */ std::uint64_t Offset,
            /* [in] */ KIoBuffer& IoBuffer,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ TransferContext* Async
            ) override;

        ktl::StatusCode
        Copy(
            /* [in] */ IoPriority Priority,
            /* [in] */ std::uint64_t SourceOffset,
            /* [in] */ std::uint64_t TargetOffset,
            /* [in][byte_count(Length)] */ void* Buffer,
            /* [in] */ std::uint32_t Length,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ TransferContext* Async
            ) override;

        ktl::StatusCode
        Copy(
            /* [in] */ IoPriority Priority,
            /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
            /* [in] */ std::uint64_t SourceOffset,
            /* [in] */ std::uint64_t TargetOffset,
            /* [in][byte_count(Length)] */ void* Buffer,
            /* [in] */ std::uint32_t Length,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ TransferContext* Async
            ) override;

        ktl::StatusCode
        Copy(
            /* [in] */ IoPriority Priority,
            /* [in] */ std::uint64_t SourceOffset,
            /* [in] */ std::uint64_t TargetOffset,
            /* [in] */ KIoBuffer& IoBuffer,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ TransferContext* Async
            ) override;

        ktl::StatusCode
        Copy(
            /* [in] */ IoPriority Priority,
            /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
            /* [in] */ std::uint64_t SourceOffset,
            /* [in] */ std::uint64_t TargetOffset,
            /* [in] */ KIoBuffer& IoBuffer,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ TransferContext* Async
            ) override;

        ktl::StatusCode
        AllocateFlush(
            /* [out] */ FlushContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag
            ) override;

        ktl::StatusCode
        Flush(
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ FlushContext* Async
            ) override;

        ktl::Awaitable<ktl::StatusCode>
        FlushAsync(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ FlushContext* Async
            ) override;

        ktl::StatusCode
        AllocateTrim(
            /* [out] */ TrimContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag
            ) override;

        ktl::StatusCode
        Trim(
            /* [in] */ std::uint64_t TrimFrom,
            /* [in] */ std::uint64_t TrimToPlusOne,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ TrimContext* Async
            ) override;

        Awaitable<ktl::StatusCode>
        TrimAsync(
            /* [in] */ std::uint64_t TrimFrom,
            /* [in] */ std::uint64_t TrimToPlusOne,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ TrimContext* Async = nullptr
            ) override;

        ktl::StatusCode
        AllocateQueryAllocations(
            /* [out] */ QueryAllocationsContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag
            ) override;

        ktl::StatusCode
        QueryAllocations(
            /* [in] */ std::uint64_t QueryFrom,
            /* [in] */ std::uint64_t Length,
            /* [in][out] */ std::vector<AllocatedRange>& Results,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ QueryAllocationsContext* Async
            ) override;

        Awaitable<ktl::StatusCode>
        QueryAllocationsAsync(
            /* [in] */ std::uint64_t QueryFrom,
            /* [in] */ std::uint64_t Length,
            /* [in][out] */ std::vector<AllocatedRange>& Results,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ QueryAllocationsContext* Async
            ) override;
        
        void
        CancelAll(
            ) override;

        void
        Close(
            ) override;

        void
        SetBackgroundQueueLength(
            /* [in] */ std::uint32_t BackgroundQueueLength
            ) override;

    private:

        struct TransferBuffer {
            TransferBuffer(void* data, std::uint32_t length) : Data(data), Length(length) {}
            TransferBuffer(KIoBuffer& segments) : Length(segments.QuerySize()), Segments(&segments) {}

            void* Data = nullptr;
            std::uint32_t Length;
            KIoBuffer* Segments = nullptr;
        };

        struct TransferRequest {
            IoPriority Priority;
            TransferType Type;
            std::uint64_t Offset;
            TransferBuffer Buffer;
            std::optional<std::uint64_t> CopyTarget = {};
        };

        template<class Context, class Base>
        ktl::StatusCode AllocateContext(KSharedPtr<Base>& result, std::uint32_t tag);
        template<class Context, class Base = Context>
        ktl::StatusCode PrepareContext(KSharedPtr<Context>& context, bool requiresWrite, Base* reuse = nullptr);
        void InitializeTransfer(const TransferRequest& request, TransferStandard& context);
        ktl::StatusCode StartTransfer(const TransferRequest& request, KAsyncContextBase::CompletionCallback completion,
                                      KAsyncContextBase* parent, TransferContext* reuse);
        Awaitable<ktl::StatusCode> StartTransferAsync(TransferRequest request, KAsyncContextBase* parent,
                                                       TransferContext* reuse);

        // A packet can batch adjacent transfers, and a transfer can span packets.
        // Each packet holds one reference per transfer, not one per buffer.
        static constexpr auto MaxIoSize = ktl::BlockFileBackend::MaxIoSize;
        static constexpr auto MaxBlocksPerIo = ktl::BlockFileBackend::MaxBuffers;

        struct IoPacket {
            IoPacket* Next;
            IoPriority Priority;
            TransferType Type;
            bool IsCopy;
            std::uint64_t Offset;
            std::uint64_t TargetOffset;
            std::uint32_t Length;
            std::uint32_t NumBuffers;
            std::span<std::byte> Buffers[MaxBlocksPerIo];
            std::uint32_t NumTransferPackets;
            TransferStandard* TransferPackets[MaxBlocksPerIo];

            bool CanAppend(const TransferStandard& transfer) const;
        };

        struct RequestQueue {
            KNodeList<TransferStandard> Queue;
            TransferStandard* Current = nullptr;
            std::uint32_t Offset = 0;
            std::span<std::byte> Remaining;
            KIoBufferElement* NextElement = nullptr;

            bool IsEmpty() const { return !Current && Queue.IsEmpty(); }
            void StartRequest();
            std::span<std::byte> TakeBuffer(std::uint32_t limit);
        };

        static CreateContext::SPtr AllocateCreateContext(std::wstring_view name, OpenParameters parameters,
            KBlockFile::SPtr& result, KAllocator& allocator);
        ktl::StatusCode Open(std::wstring&& name, const OpenParameters& parameters);

        void DispatchIoPackets(std::unique_lock<std::mutex> lock, IoPacket* completed = nullptr,
                               ktl::StatusCode status = ktl::status::success);
        void RetireIoPacket(IoPacket* packet, ktl::StatusCode status, KNodeList<TransferStandard>& ready);

        bool FillIoPacket(IoPacket* packet);
        ktl::StatusCode SendIoPacket(IoPacket* packet);
        void CompleteIoPacket(IoPacket* packet, ktl::StatusCode status);

        std::mutex _QueueLock;
        ktl::BlockFileBackend _Backend;
        std::wstring _FileName;
        bool _IsWriteThrough = false;
        bool _IsSparseFile = false;
        bool _IsReadOnlyFile = false;
        std::uint64_t _FileSize = 0;
        std::uint32_t _PageSize = opensf::os::page_size();
        RequestQueue _Foreground;
        RequestQueue _Background;
        IoPacket* _FreePackets = nullptr;
        std::uint32_t _NumForegroundIoPacketsOutstanding = 0;
        std::uint32_t _NumBackgroundIoPacketsOutstanding = 0;
        std::uint32_t _MaxBackground = 2;

        KInstrumentedComponent::SPtr _InstrumentedComponent;

};


KBlockFile::~KBlockFile(
    )
{
}

KBlockFile::KBlockFile(
    )
{
}

KBlockFileStandard::CreateContext::SPtr KBlockFileStandard::AllocateCreateContext(
    std::wstring_view name, OpenParameters parameters, KBlockFile::SPtr& result, KAllocator& allocator)
try
{
    // The caller's view may expire as soon as the operation is submitted.
    std::wstring ownedName(name);
    return new (KTL_TAG_FILE, allocator) CreateContext(std::move(ownedName), parameters, result);
}
catch (const std::bad_alloc&) { return nullptr; }

ktl::StatusCode KBlockFileStandard::StartCreate(std::wstring_view name, OpenParameters parameters,
    KBlockFile::SPtr& result, KAsyncContextBase::CompletionCallback completion,
    KAsyncContextBase* parent, KAllocator& allocator)
{
    auto context = AllocateCreateContext(name, parameters, result, allocator);
    if (!context) { return ktl::status::insufficient_resources; }
    context->Start(parent, completion);
    return ktl::status::pending;
}

ktl::Awaitable<ktl::StatusCode> KBlockFileStandard::StartCreateAsync(std::wstring_view name,
    OpenParameters parameters, KBlockFile::SPtr& result, KAsyncContextBase* parent, KAllocator& allocator)
{
    auto context = AllocateCreateContext(name, parameters, result, allocator);
    if (!context) { co_return ktl::status::insufficient_resources; }
    ktl::kasync::InplaceStartAwaiter awaiter(*context, parent, nullptr);
    co_return co_await awaiter;
}

ktl::StatusCode KBlockFile::Create(
    /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
    /* [out] */ KBlockFile::SPtr& File, /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag)
{
    return Create(FileName, IsWriteThrough, Disposition, CreateOptions{}, DefaultQueueDepth,
        File, Completion, ParentAsync, Allocator, AllocationTag);
}

ktl::Awaitable<ktl::StatusCode> KBlockFile::CreateAsync(
    /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
    /* [out] */ KBlockFile::SPtr& File,
    /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag)
{
    return CreateAsync(FileName, IsWriteThrough, Disposition, CreateOptions{}, DefaultQueueDepth,
        File, ParentAsync, Allocator, AllocationTag);
}

ktl::StatusCode KBlockFile::Create(
    /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
    /* [in] */ CreateOptions Options,
    /* [out] */ KBlockFile::SPtr& File, /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag)
{
    return Create(FileName, IsWriteThrough, Disposition, Options, DefaultQueueDepth,
        File, Completion, ParentAsync, Allocator, AllocationTag);
}

ktl::Awaitable<ktl::StatusCode> KBlockFile::CreateAsync(
    /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
    /* [in] */ CreateOptions Options,
    /* [out] */ KBlockFile::SPtr& File,
    /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag)
{
    return CreateAsync(FileName, IsWriteThrough, Disposition, Options, DefaultQueueDepth,
        File, ParentAsync, Allocator, AllocationTag);
}

ktl::StatusCode KBlockFile::Create(
    /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
    /* [in] */ CreateOptions Options, /* [in] */ std::uint32_t QueueDepth,
    /* [out] */ KBlockFile::SPtr& File, /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag)
{
    return KBlockFileStandard::StartCreate(FileName,
        {Disposition, Options, QueueDepth, AllocationTag, IsWriteThrough, false},
        File, Completion, ParentAsync, Allocator);
}

ktl::Awaitable<ktl::StatusCode> KBlockFile::CreateAsync(
    /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
    /* [in] */ CreateOptions Options, /* [in] */ std::uint32_t QueueDepth,
    /* [out] */ KBlockFile::SPtr& File,
    /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag)
{
    return KBlockFileStandard::StartCreateAsync(FileName,
        {Disposition, Options, QueueDepth, AllocationTag, IsWriteThrough, false},
        File, ParentAsync, Allocator);
}

ktl::StatusCode KBlockFile::CreateSparseFile(
    /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
    /* [out] */ KBlockFile::SPtr& File, /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag)
{
    return CreateSparseFile(FileName, IsWriteThrough, Disposition, eNoIntermediateBuffering, DefaultQueueDepth,
        File, Completion, ParentAsync, Allocator, AllocationTag);
}

ktl::Awaitable<ktl::StatusCode> KBlockFile::CreateSparseFileAsync(
    /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
    /* [out] */ KBlockFile::SPtr& File,
    /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag)
{
    return CreateSparseFileAsync(FileName, IsWriteThrough, Disposition, eNoIntermediateBuffering, DefaultQueueDepth,
        File, ParentAsync, Allocator, AllocationTag);
}

ktl::StatusCode KBlockFile::CreateSparseFile(
    /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
    /* [in] */ CreateOptions Options,
    /* [out] */ KBlockFile::SPtr& File, /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag)
{
    return CreateSparseFile(FileName, IsWriteThrough, Disposition, Options, DefaultQueueDepth,
        File, Completion, ParentAsync, Allocator, AllocationTag);
}

ktl::Awaitable<ktl::StatusCode> KBlockFile::CreateSparseFileAsync(
    /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
    /* [in] */ CreateOptions Options,
    /* [out] */ KBlockFile::SPtr& File,
    /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag)
{
    return CreateSparseFileAsync(FileName, IsWriteThrough, Disposition, Options, DefaultQueueDepth,
        File, ParentAsync, Allocator, AllocationTag);
}

ktl::StatusCode KBlockFile::CreateSparseFile(
    /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
    /* [in] */ CreateOptions Options, /* [in] */ std::uint32_t QueueDepth,
    /* [out] */ KBlockFile::SPtr& File, /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag)
{
    return KBlockFileStandard::StartCreate(FileName,
        {Disposition, Options, QueueDepth, AllocationTag, IsWriteThrough, true},
        File, Completion, ParentAsync, Allocator);
}

ktl::Awaitable<ktl::StatusCode> KBlockFile::CreateSparseFileAsync(
    /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
    /* [in] */ CreateOptions Options, /* [in] */ std::uint32_t QueueDepth,
    /* [out] */ KBlockFile::SPtr& File,
    /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag)
{
    return KBlockFileStandard::StartCreateAsync(FileName,
        {Disposition, Options, QueueDepth, AllocationTag, IsWriteThrough, true},
        File, ParentAsync, Allocator);
}

void
KBlockFile::SetBackgroundQueueLength(
    /* [in] */ std::uint32_t
    )
{
}

KBlockFile::SetSystemIoPriorityHintContext::~SetSystemIoPriorityHintContext(
    )
{
}

KBlockFile::SetSystemIoPriorityHintContext::SetSystemIoPriorityHintContext(
    )
{
}

KBlockFile::EndOfFileContext::~EndOfFileContext(
    )
{
}

KBlockFile::EndOfFileContext::EndOfFileContext(
    )
{
}

KBlockFile::TrimContext::~TrimContext(
    )
{
}

KBlockFile::TrimContext::TrimContext(
    )
{
}

KBlockFile::QueryAllocationsContext::~QueryAllocationsContext(
    )
{
}

KBlockFile::QueryAllocationsContext::QueryAllocationsContext(
    )
{
}

KBlockFile::TransferContext::~TransferContext(
    )
{
}

KBlockFile::TransferContext::TransferContext(
    )
{
}

KBlockFile::FlushContext::~FlushContext(
    )
{
}

KBlockFile::FlushContext::FlushContext(
    )
{
}

KBlockFileStandard::KBlockFileStandard() = default;

const wchar_t*
KBlockFileStandard::GetFileName(
    )
{
    return _FileName.c_str();
}

std::uint64_t
KBlockFileStandard::QueryFileSize(
    )
{
    return _FileSize;
}


bool
KBlockFileStandard::IsWriteThrough(
    )

/*++

Routine Description:

    This routine returns whether or not the file has been opened write-through.  The user of this class will need to call
    'Flush' to guarantee that data made it past the disk's internal cache if 'IsWriteThrough' is not set properly.

Arguments:

    None.

Return Value:

    FALSE   - The file is not opened in write-through mode.

    TRUE    - The file is opened in write-through mode.

--*/

{
    return _IsWriteThrough;
}

bool
KBlockFileStandard::IsSparseFile(
    )

/*++

Routine Description:

    This routine returns whether or not the file is a sparse file or not

Arguments:

    None.

Return Value:

    FALSE   - The file is not a sparse file

    TRUE    - The file is a sparse file

--*/

{
    return _IsSparseFile;
}

ktl::StatusCode
KBlockFileStandard::SetSparseFile(
    /* [in] */ bool IsSparseFile
    )

/*++

Routine Description:

    This routine returns whether or not the file is a sparse file or not

Arguments:

    None.

Return Value:

    FALSE   - The file is not a sparse file

    TRUE    - The file is a sparse file

--*/

{
    if (! IsSparseFile)
    {
        KTraceFailedAsyncRequest(ktl::status::invalid_parameter, nullptr, (std::uint64_t)this, 0);
        return(ktl::status::invalid_parameter);
    }
    
    if (_IsSparseFile) { return ktl::status::success; }
    auto status = _Backend.EnableSparse();
    if (!ktl::status::succeeded(status)) { return status; }
    _IsSparseFile = true;
    return ktl::status::success;
}

template<class Context, class Base>
ktl::StatusCode KBlockFileStandard::AllocateContext(KSharedPtr<Base>& result, std::uint32_t tag)
{
    auto context = new (tag, GetThisAllocator()) Context;
    if (!context) { return ktl::status::insufficient_resources; }
    result = context;
    return ktl::status::success;
}

template<class Context, class Base>
ktl::StatusCode KBlockFileStandard::PrepareContext(KSharedPtr<Context>& context, bool requiresWrite, Base* reuse)
{
    if (_IsReadOnlyFile && requiresWrite) { return ktl::status::access_denied; }
    if (reuse)
    {
        context = static_cast<Context*>(reuse);
        if (context->Status() != K_STATUS_NOT_STARTED) { context->Reuse(); }
    }
    else
    {
        auto status = AllocateContext<Context>(context, KTL_TAG_FILE);
        if (!ktl::status::succeeded(status)) { return status; }
    }
    context->_File = this;
    return ktl::status::success;
}

ktl::StatusCode KBlockFileStandard::SetFileSize(std::uint64_t size,
    KAsyncContextBase::CompletionCallback completion, KAsyncContextBase* parent)
{
    SetFileSizeContext::SPtr context;
    auto status = PrepareContext(context, true);
    if (!ktl::status::succeeded(status)) { return status; }
    context->_FileSize = size;
    context->Start(parent, completion);
    return ktl::status::pending;
}

Awaitable<ktl::StatusCode> KBlockFileStandard::SetFileSizeAsync(std::uint64_t size, KAsyncContextBase* parent)
{
    SetFileSizeContext::SPtr context;
    auto status = PrepareContext(context, true);
    if (!ktl::status::succeeded(status)) { co_return status; }
    context->_FileSize = size;
    ktl::kasync::InplaceStartAwaiter awaiter(*context, parent, nullptr);
    co_return co_await awaiter;
}

ktl::StatusCode KBlockFileStandard::AllocateSetSystemIoPriorityHint(
    SetSystemIoPriorityHintContext::SPtr& async, std::uint32_t tag)
{
    return AllocateContext<SetSystemIoPriorityHintStandard>(async, tag);
}

ktl::StatusCode KBlockFileStandard::SetSystemIoPriorityHint(SystemIoPriorityHint,
    KAsyncContextBase::CompletionCallback completion, KAsyncContextBase* parent, SetSystemIoPriorityHintContext* reuse)
{
    SetSystemIoPriorityHintStandard::SPtr context;
    auto status = PrepareContext(context, false, reuse);
    if (!ktl::status::succeeded(status)) { return status; }
    context->Start(parent, completion);
    return ktl::status::pending;
}



ktl::StatusCode KBlockFileStandard::AllocateEndOfFileContext(EndOfFileContext::SPtr& async, std::uint32_t tag)
{
    return AllocateContext<EndOfFileStandard>(async, tag);
}

ktl::StatusCode KBlockFileStandard::SetEndOfFile(std::int64_t size, KAsyncContextBase::CompletionCallback completion,
    KAsyncContextBase* parent, EndOfFileContext* reuse)
{
    EndOfFileStandard::SPtr context;
    auto status = PrepareContext(context, true, reuse);
    if (!ktl::status::succeeded(status)) { return status; }
    context->_Size = size;
    context->_Result = nullptr;
    context->Start(parent, completion);
    return ktl::status::pending;
}

Awaitable<ktl::StatusCode> KBlockFileStandard::SetEndOfFileAsync(std::int64_t size,
    KAsyncContextBase* parent, EndOfFileContext* reuse)
{
    EndOfFileStandard::SPtr context;
    auto status = PrepareContext(context, true, reuse);
    if (!ktl::status::succeeded(status)) { co_return status; }
    context->_Size = size;
    context->_Result = nullptr;
    ktl::kasync::InplaceStartAwaiter awaiter(*context, parent, nullptr);
    co_return co_await awaiter;
}

ktl::StatusCode KBlockFileStandard::GetEndOfFile(std::int64_t& size, KAsyncContextBase::CompletionCallback completion,
    KAsyncContextBase* parent, EndOfFileContext* reuse)
{
    EndOfFileStandard::SPtr context;
    auto status = PrepareContext(context, false, reuse);
    if (!ktl::status::succeeded(status)) { return status; }
    context->_Result = &size;
    context->Start(parent, completion);
    return ktl::status::pending;
}

Awaitable<ktl::StatusCode> KBlockFileStandard::GetEndOfFileAsync(std::int64_t& size,
    KAsyncContextBase* parent, EndOfFileContext* reuse)
{
    EndOfFileStandard::SPtr context;
    auto status = PrepareContext(context, false, reuse);
    if (!ktl::status::succeeded(status)) { co_return status; }
    context->_Result = &size;
    ktl::kasync::InplaceStartAwaiter awaiter(*context, parent, nullptr);
    co_return co_await awaiter;
}

ktl::StatusCode KBlockFileStandard::AllocateTransfer(TransferContext::SPtr& async, std::uint32_t allocationTag)
{
    return AllocateContext<TransferStandard>(async, allocationTag);
}

void KBlockFileStandard::InitializeTransfer(const TransferRequest& request, TransferStandard& context)
{
    context._Priority = request.Priority;
    context._TransferType = request.Type;
    context._Offset = request.Offset;
    context._IsCopy = request.CopyTarget.has_value();
    context._TargetOffset = request.CopyTarget.value_or(0);
    context._Buffer = request.Buffer.Data;
    context._Length = request.Buffer.Length;
    context._IoBuffer = request.Buffer.Segments;
    context._InstrumentedOperation.SetInstrumentedComponent(*_InstrumentedComponent);
    auto bytes = static_cast<std::int64_t>(request.Buffer.Length);
    std::atomic_ref(g_BlockFileNumBytesReceived).fetch_add(request.CopyTarget ? 2 * bytes : bytes);
}

ktl::StatusCode KBlockFileStandard::StartTransfer(const TransferRequest& request,
    KAsyncContextBase::CompletionCallback completion, KAsyncContextBase* parent, TransferContext* reuse)
{
    TransferStandard::SPtr context;
    auto status = PrepareContext(context, request.Type == eWrite || request.CopyTarget, reuse);
    if (!ktl::status::succeeded(status)) { return status; }
    InitializeTransfer(request, *context);
    context->Start(parent, completion);
    return ktl::status::pending;
}

Awaitable<ktl::StatusCode> KBlockFileStandard::StartTransferAsync(TransferRequest request,
    KAsyncContextBase* parent, TransferContext* reuse)
{
    TransferStandard::SPtr context;
    // Only segmented writes historically failed before starting the coroutine's context.
    auto status = PrepareContext(context, request.Type == eWrite && request.Buffer.Segments, reuse);
    if (!ktl::status::succeeded(status)) { co_return status; }
    InitializeTransfer(request, *context);
    ktl::kasync::InplaceStartAwaiter awaiter(*context, parent, nullptr);
    co_return co_await awaiter;
}

ktl::StatusCode KBlockFileStandard::Transfer(IoPriority priority, TransferType type, std::uint64_t offset,
    void* buffer, std::uint32_t length, KAsyncContextBase::CompletionCallback completion,
    KAsyncContextBase* parent, TransferContext* reuse)
{
    return StartTransfer({priority, type, offset, {buffer, length}}, completion, parent, reuse);
}

ktl::StatusCode KBlockFileStandard::Transfer(IoPriority priority, SystemIoPriorityHint, TransferType type,
    std::uint64_t offset, void* buffer, std::uint32_t length, KAsyncContextBase::CompletionCallback completion,
    KAsyncContextBase* parent, TransferContext* reuse)
{
    return Transfer(priority, type, offset, buffer, length, completion, parent, reuse);
}

Awaitable<ktl::StatusCode> KBlockFileStandard::TransferAsync(IoPriority priority, SystemIoPriorityHint,
    TransferType type, std::uint64_t offset, void* buffer, std::uint32_t length,
    KAsyncContextBase* parent, TransferContext* reuse)
{
    return StartTransferAsync({priority, type, offset, {buffer, length}}, parent, reuse);
}

Awaitable<ktl::StatusCode> KBlockFileStandard::TransferAsync(IoPriority priority, SystemIoPriorityHint,
    TransferType type, std::uint64_t offset, KIoBuffer& buffer, KAsyncContextBase* parent, TransferContext* reuse)
{
    return StartTransferAsync({priority, type, offset, buffer}, parent, reuse);
}

ktl::StatusCode KBlockFileStandard::Transfer(IoPriority priority, TransferType type, std::uint64_t offset,
    KIoBuffer& buffer, KAsyncContextBase::CompletionCallback completion, KAsyncContextBase* parent,
    TransferContext* reuse)
{
    return StartTransfer({priority, type, offset, buffer}, completion, parent, reuse);
}

ktl::StatusCode KBlockFileStandard::Transfer(IoPriority priority, SystemIoPriorityHint, TransferType type,
    std::uint64_t offset, KIoBuffer& buffer, KAsyncContextBase::CompletionCallback completion,
    KAsyncContextBase* parent, TransferContext* reuse)
{
    return Transfer(priority, type, offset, buffer, completion, parent, reuse);
}

ktl::StatusCode KBlockFileStandard::Copy(IoPriority priority, std::uint64_t source, std::uint64_t target,
    void* buffer, std::uint32_t length, KAsyncContextBase::CompletionCallback completion,
    KAsyncContextBase* parent, TransferContext* reuse)
{
    return StartTransfer({priority, eRead, source, {buffer, length}, target}, completion, parent, reuse);
}

ktl::StatusCode KBlockFileStandard::Copy(IoPriority priority, SystemIoPriorityHint, std::uint64_t source,
    std::uint64_t target, void* buffer, std::uint32_t length, KAsyncContextBase::CompletionCallback completion,
    KAsyncContextBase* parent, TransferContext* reuse)
{
    return Copy(priority, source, target, buffer, length, completion, parent, reuse);
}

ktl::StatusCode KBlockFileStandard::Copy(IoPriority priority, std::uint64_t source, std::uint64_t target,
    KIoBuffer& buffer, KAsyncContextBase::CompletionCallback completion, KAsyncContextBase* parent,
    TransferContext* reuse)
{
    return StartTransfer({priority, eRead, source, buffer, target}, completion, parent, reuse);
}

ktl::StatusCode KBlockFileStandard::Copy(IoPriority priority, SystemIoPriorityHint, std::uint64_t source,
    std::uint64_t target, KIoBuffer& buffer, KAsyncContextBase::CompletionCallback completion,
    KAsyncContextBase* parent, TransferContext* reuse)
{
    return Copy(priority, source, target, buffer, completion, parent, reuse);
}

ktl::StatusCode KBlockFileStandard::AllocateFlush(FlushContext::SPtr& async, std::uint32_t allocationTag)
{
    return AllocateContext<FlushStandard>(async, allocationTag);
}

ktl::StatusCode KBlockFileStandard::Flush(KAsyncContextBase::CompletionCallback completion,
    KAsyncContextBase* parent, FlushContext* reuse)
{
    FlushStandard::SPtr context;
    auto status = PrepareContext(context, true, reuse);
    if (!ktl::status::succeeded(status)) { return status; }
    context->Start(parent, completion);
    return ktl::status::pending;
}

ktl::Awaitable<ktl::StatusCode> KBlockFileStandard::FlushAsync(KAsyncContextBase* parent, FlushContext* reuse)
{
    FlushStandard::SPtr context;
    auto status = PrepareContext(context, true, reuse);
    if (!ktl::status::succeeded(status)) { co_return status; }
    ktl::kasync::InplaceStartAwaiter awaiter(*context, parent, nullptr);
    co_return co_await awaiter;
}


ktl::StatusCode KBlockFileStandard::AllocateTrim(TrimContext::SPtr& async, std::uint32_t tag)
{
    if (!_IsSparseFile) { return ktl::status::not_supported; }
    return AllocateContext<TrimStandard>(async, tag);
}

ktl::StatusCode KBlockFileStandard::Trim(std::uint64_t from, std::uint64_t end,
    KAsyncContextBase::CompletionCallback completion, KAsyncContextBase* parent, TrimContext* reuse)
{
    if (!_IsSparseFile) { return ktl::status::not_supported; }
    TrimStandard::SPtr context;
    auto status = PrepareContext(context, true, reuse);
    if (!ktl::status::succeeded(status)) { return status; }
    context->_TrimFrom = from;
    context->_TrimToPlusOne = end;
    context->Start(parent, completion);
    return ktl::status::pending;
}

Awaitable<ktl::StatusCode> KBlockFileStandard::TrimAsync(std::uint64_t from, std::uint64_t end,
    KAsyncContextBase* parent, TrimContext* reuse)
{
    if (!_IsSparseFile) { co_return ktl::status::not_supported; }
    TrimStandard::SPtr context;
    auto status = PrepareContext(context, true, reuse);
    if (!ktl::status::succeeded(status)) { co_return status; }
    context->_TrimFrom = from;
    context->_TrimToPlusOne = end;
    ktl::kasync::InplaceStartAwaiter awaiter(*context, parent, nullptr);
    co_return co_await awaiter;
}

ktl::StatusCode KBlockFileStandard::AllocateQueryAllocations(QueryAllocationsContext::SPtr& async, std::uint32_t tag)
{
    if (!_IsSparseFile) { return ktl::status::not_supported; }
    return AllocateContext<QueryAllocationsStandard>(async, tag);
}

ktl::StatusCode KBlockFileStandard::QueryAllocations(std::uint64_t from, std::uint64_t length,
    std::vector<AllocatedRange>& results, KAsyncContextBase::CompletionCallback completion,
    KAsyncContextBase* parent, QueryAllocationsContext* reuse)
{
    if (!_IsSparseFile) { return ktl::status::not_supported; }
    QueryAllocationsStandard::SPtr context;
    auto status = PrepareContext(context, false, reuse);
    if (!ktl::status::succeeded(status)) { return status; }
    context->_QueryFrom = from;
    context->_Length = length;
    context->_Results = &results;
    context->Start(parent, completion);
    return ktl::status::pending;
}

Awaitable<ktl::StatusCode> KBlockFileStandard::QueryAllocationsAsync(std::uint64_t from, std::uint64_t length,
    std::vector<AllocatedRange>& results, KAsyncContextBase* parent, QueryAllocationsContext* reuse)
{
    if (!_IsSparseFile) { co_return ktl::status::not_supported; }
    QueryAllocationsStandard::SPtr context;
    auto status = PrepareContext(context, false, reuse);
    if (!ktl::status::succeeded(status)) { co_return status; }
    context->_QueryFrom = from;
    context->_Length = length;
    context->_Results = &results;
    ktl::kasync::InplaceStartAwaiter awaiter(*context, parent, nullptr);
    co_return co_await awaiter;
}


void
KBlockFileStandard::CancelAll(
    )

/*++

Routine Description:

    This routine will cancel all operations.

Arguments:

    None.

Return Value:

    None.

--*/

{
    TransferStandard* transfer;

    for (;;) {

        std::unique_lock lock(_QueueLock);
        transfer = _Foreground.Queue.RemoveHead();
        if (!transfer) {
            transfer = _Background.Queue.RemoveHead();
        }

        if (!transfer) {

            //
            // Nothing left to cancel.
            //

            break;
        }

        ktl::Invariant(transfer->_InQueue, "transfer->_InQueue");
        transfer->_InQueue = false;
        ktl::Invariant(!transfer->_RefCount, "!transfer->_RefCount");
        lock.unlock();

        //
        // Complete the transfer packet as canceled.
        //

        transfer->Complete(ktl::status::cancelled);
    }
}

void
KBlockFileStandard::Close()
{
    _Backend.Close();
}

void
KBlockFileStandard::SetBackgroundQueueLength(
    /* [in] */ std::uint32_t BackgroundQueueLength
    )
{
    std::lock_guard lock(_QueueLock);
    _MaxBackground = BackgroundQueueLength;
}

KBlockFileStandard::~KBlockFileStandard()
{
    Close();
    while (auto packet = _FreePackets)
    {
        _FreePackets = packet->Next;
        _delete(packet);
    }
}

ktl::StatusCode KBlockFileStandard::Open(std::wstring&& name, const OpenParameters& parameters)
{
    if (!parameters.QueueDepth || parameters.QueueDepth > DefaultQueueDepth)
    {
        return ktl::status::invalid_parameter;
    }

    auto status = KInstrumentedComponent::Create(_InstrumentedComponent, GetThisAllocator(), GetThisAllocationTag());
    if (!ktl::status::succeeded(status)) {
        KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)this, 0);
        return status;
    }

    _FileName = std::move(name);
    _IsWriteThrough = parameters.WriteThrough;
    _IsSparseFile = parameters.Sparse;
    _IsReadOnlyFile = (parameters.Options & eReadOnly) != 0;
    for (std::uint32_t i = 0; i < parameters.QueueDepth; ++i)
    {
        auto packet = new (parameters.AllocationTag, GetThisAllocator()) IoPacket{};
        if (!packet) { return ktl::status::insufficient_resources; }
        packet->Next = _FreePackets;
        _FreePackets = packet;
    }

    status = _Backend.Open(_FileName, parameters.Disposition, parameters.Options, _IsSparseFile, _IsWriteThrough, _FileSize);
    if (!ktl::status::succeeded(status)) { return status; }
    _InstrumentedComponent->SetComponentName(_FileName);
    _InstrumentedComponent->SetReportFrequency(DefaultReportFrequency);
    return ktl::status::success;
}

void
KBlockFileStandard::DispatchIoPackets(std::unique_lock<std::mutex> lock, IoPacket* completed, ktl::StatusCode status)
{
    KNodeList<TransferStandard> ready;
    for (;;)
    {
        if (completed) { RetireIoPacket(completed, status, ready); }
        auto packet = _FreePackets;
        if (!packet || !FillIoPacket(packet)) { break; }
        _FreePackets = packet->Next;

        lock.unlock();
        status = SendIoPacket(packet);
        // An accepted packet belongs to Asio. Retire synchronous failures without recursion.
        completed = status == ktl::status::pending ? nullptr : packet;
        lock.lock();
    }

    if (DisableDiskIo)
    {
        for (auto queue : {&_Foreground, &_Background})
        {
            while (auto transfer = queue->Queue.RemoveHead())
            {
                transfer->_InQueue = false;
                transfer->_Status = ktl::status::no_such_device;
                ready.AppendTail(transfer, &TransferStandard::ListEntry);
            }
        }
    }
    lock.unlock();

    // Complete schedules the caller's callback on its KTL async context.
    while (auto transfer = ready.RemoveHead())
    {
        auto result = transfer->_Status;
        if (!ktl::status::succeeded(result))
        {
            KTraceFailedAsyncRequest(result, transfer, transfer->_Offset, transfer->_Length);
            KTraceFailedAsyncRequest(result, transfer, transfer->_TargetOffset, transfer->_Length);
        }
        transfer->_InstrumentedOperation.EndOperation(transfer->_Length);
        bool completedTransfer = transfer->Complete(result);
        ktl::DebugAssert([&] { return static_cast<bool>(completedTransfer); });
    }
}

bool
KBlockFileStandard::IoPacket::CanAppend(const TransferStandard& transfer) const
{
    return Type == transfer._TransferType && IsCopy == transfer._IsCopy &&
           Offset + Length == transfer._Offset &&
           (!IsCopy || TargetOffset + Length == transfer._TargetOffset);
}

bool
KBlockFileStandard::FillIoPacket(IoPacket* packet)
{
    const bool background = _Foreground.IsEmpty();
    if (background && (_NumForegroundIoPacketsOutstanding || _Background.IsEmpty() ||
                       _NumBackgroundIoPacketsOutstanding >= _MaxBackground))
    {
        return false;
    }

    auto& queue = background ? _Background : _Foreground;
    if (!queue.Current) { queue.StartRequest(); }
    packet->Priority = background ? eBackground : eForeground;
    packet->Type = queue.Current->_TransferType;
    packet->IsCopy = queue.Current->_IsCopy;
    packet->Offset = queue.Current->_Offset + queue.Offset;
    packet->TargetOffset = queue.Current->_TargetOffset + queue.Offset;
    packet->Length = 0;
    packet->NumBuffers = 0;
    packet->NumTransferPackets = 0;

    const auto bufferLimit = NoScatterGather ? 1u : MaxBlocksPerIo;
    for (;;)
    {
        auto transfer = queue.Current;
        if (!packet->Length || !queue.Offset)
        {
            packet->TransferPackets[packet->NumTransferPackets++] = transfer;
        }
        auto bytes = queue.TakeBuffer(MaxIoSize - packet->Length);
        packet->Buffers[packet->NumBuffers++] = bytes;
        packet->Length += static_cast<std::uint32_t>(bytes.size());

        if (packet->Length == MaxIoSize || packet->NumBuffers == bufferLimit)
        {
            // Hold the unfinished request until its next packet can be built.
            if (queue.Current) { ++transfer->_RefCount; }
            break;
        }
        if (queue.Current) { continue; }

        auto next = queue.Queue.PeekHead();
        if (!next || !packet->CanAppend(*next)) { break; }
        queue.StartRequest();
    }

    if (background) { ++_NumBackgroundIoPacketsOutstanding; }
    else { ++_NumForegroundIoPacketsOutstanding; }
    return true;
}

void
KBlockFileStandard::RequestQueue::StartRequest()
{
    Current = Queue.RemoveHead();
    ktl::Invariant(Current && Current->_InQueue && !Current->_RefCount,
        "Current && Current->_InQueue && !Current->_RefCount");
    Current->_InQueue = false;
    Current->_RefCount = 1;
    Offset = 0;
    if (Current->_IoBuffer) { NextElement = Current->_IoBuffer->First(); }
    else { Remaining = {static_cast<std::byte*>(Current->_Buffer), Current->_Length}; }
}

std::span<std::byte>
KBlockFileStandard::RequestQueue::TakeBuffer(std::uint32_t limit)
{
    while (Remaining.empty())
    {
        ktl::Invariant(static_cast<bool>(NextElement), "NextElement");
        auto data = const_cast<void*>(NextElement->GetBuffer());
        Remaining = {static_cast<std::byte*>(data), NextElement->QuerySize()};
        NextElement = Current->_IoBuffer->Next(*NextElement);
    }

    auto bytes = Remaining.first(std::min<std::size_t>(limit, Remaining.size()));
    Remaining = Remaining.subspan(bytes.size());
    Offset += static_cast<std::uint32_t>(bytes.size());
    if (Offset == Current->_Length)
    {
        Current = nullptr;
        NextElement = nullptr;
    }
    return bytes;
}

ktl::StatusCode
KBlockFileStandard::SendIoPacket(IoPacket* packet)
{
    std::atomic_ref(g_BlockFileNumBytesSent).fetch_add(packet->Length);
    return _Backend.Submit(packet->Type, packet->Offset, {packet->Buffers, packet->NumBuffers},
        [this, packet](ktl::StatusCode status) { CompleteIoPacket(packet, status); });
}


void
KBlockFileStandard::CompleteIoPacket(IoPacket* packet, ktl::StatusCode status)
{
    // Another packet can finish the last owning transfer while dispatch drops the lock.
    KBlockFileStandard::SPtr keepAlive(this);
    if (ktl::status::succeeded(status) && packet->IsCopy && packet->Type == eRead)
    {
        packet->Type = eWrite;
        packet->Offset = packet->TargetOffset;
        status = SendIoPacket(packet);
        if (status == ktl::status::pending) { return; }
    }
    DispatchIoPackets(std::unique_lock(_QueueLock), packet, status);
}

void
KBlockFileStandard::RetireIoPacket(IoPacket* packet, ktl::StatusCode status, KNodeList<TransferStandard>& ready)
{
    ktl::Invariant(packet->NumTransferPackets <= MaxBlocksPerIo, "packet->NumTransferPackets <= MaxBlocksPerIo");
    for (auto transfer : std::span(packet->TransferPackets, packet->NumTransferPackets))
    {
        if (!ktl::status::succeeded(status)) { transfer->_Status = status; }
        ktl::Invariant(transfer->_RefCount, "transfer->_RefCount");
        if (!--transfer->_RefCount) { ready.AppendTail(transfer, &TransferStandard::ListEntry); }
    }

    auto& outstanding = packet->Priority == eForeground
        ? _NumForegroundIoPacketsOutstanding : _NumBackgroundIoPacketsOutstanding;
    ktl::Invariant(outstanding, "outstanding");
    --outstanding;
    packet->Next = _FreePackets;
    _FreePackets = packet;
}

KBlockFileStandard::CreateContext::~CreateContext() = default;

void KBlockFileStandard::CreateContext::Execute()
{
    _File = new (_Parameters.AllocationTag, GetThisAllocator()) KBlockFileStandard;
    auto status = _File ? _File->Open(std::move(_Name), _Parameters) : ktl::status::insufficient_resources;
    if (ktl::status::succeeded(status)) { _Result.Attach(_File.Detach()); }
    else { _File.Reset(); }
    Complete(status);
}

KBlockFileStandard::SetFileSizeContext::SetFileSizeContext() = default;
KBlockFileStandard::SetFileSizeContext::~SetFileSizeContext() = default;

void
KBlockFileStandard::SetFileSizeContext::Execute()
{
    auto status = _File->_Backend.Resize(_File->_FileSize, _FileSize, _File->_IsSparseFile, GetThisAllocator());
    if (ktl::status::succeeded(status)) { _File->_FileSize = _FileSize; }
    Complete(status);
}


KBlockFileStandard::SetSystemIoPriorityHintStandard::SetSystemIoPriorityHintStandard() = default;
KBlockFileStandard::SetSystemIoPriorityHintStandard::~SetSystemIoPriorityHintStandard() = default;


KBlockFileStandard::EndOfFileStandard::EndOfFileStandard() = default;
KBlockFileStandard::EndOfFileStandard::~EndOfFileStandard() = default;

void
KBlockFileStandard::EndOfFileStandard::Execute()
{
    Complete(_Result ? _File->_Backend.GetEndOfFile(*_Result) : _File->_Backend.SetEndOfFile(_Size));
}


KBlockFileStandard::TransferStandard::TransferStandard() = default;
KBlockFileStandard::TransferStandard::~TransferStandard() = default;

void KBlockFileStandard::TransferStandard::OnStart()
{
    if (DisableDiskIo) {
        Complete(ktl::status::no_such_device);
        return;
    }

    auto status = CheckAlignment();
    if (!ktl::status::succeeded(status)) {
        KTraceFailedAsyncRequest(status, this, (std::uint64_t)_File, 0);
        Complete(status);
        return;
    }

    if (_TransferType == eWrite && _File->_IsReadOnlyFile)
    {
        // Preserve the contiguous TransferAsync EBADF completion without issuing a write.
        Complete(ktl::status::invalid_handle);
        return;
    }

    _InstrumentedOperation.BeginOperation();
    std::unique_lock lock(_File->_QueueLock);
    auto& queue = _Priority == eBackground ? _File->_Background : _File->_Foreground;
    queue.Queue.AppendTail(this, &TransferStandard::ListEntry);
    _InQueue = true;
    _File->DispatchIoPackets(std::move(lock));
}

void KBlockFileStandard::TransferStandard::OnCancel()
{
    std::unique_lock lock(_File->_QueueLock);
    // Once the first packet has been built, the transfer must drain normally.
    if (!_InQueue)
    {
        lock.unlock();
        KTraceCancelCalled(this, false, false, 0);
        return;
    }
    auto& queue = _Priority == eBackground ? _File->_Background : _File->_Foreground;
    queue.Queue.Remove(this);
    _InQueue = false;
    lock.unlock();

    KTraceCancelCalled(this, true, true, 0);
    Complete(ktl::status::cancelled);
}

void KBlockFileStandard::TransferStandard::OnReuse()
{
    ktl::Invariant(!_InQueue && !_RefCount, "!_InQueue && !_RefCount");
    _File.Reset();
    _IoBuffer.Reset();
    _Buffer = nullptr;
    _Status = ktl::status::success;
}

ktl::StatusCode KBlockFileStandard::TransferStandard::CheckAlignment() const
{
    if (!_Length || (!_Buffer && !_IoBuffer)) { return ktl::status::invalid_parameter; }

    // Both block and page alignment are powers of two. Check all low bits
    // before batching so a bad segment cannot fail a neighboring transfer.
    auto alignment = _Offset | _TargetOffset | _Length | reinterpret_cast<std::uintptr_t>(_Buffer);
    if (_IoBuffer)
    {
        for (auto elem = _IoBuffer->First(); elem; elem = _IoBuffer->Next(*elem))
        {
            alignment |= reinterpret_cast<std::uintptr_t>(elem->GetBuffer()) | elem->QuerySize();
        }
    }
    if (alignment % BlockSize)
    {
        ktl::DebugAssert([&] { return false; });
        return K_STATUS_MISALIGNED_IO;
    }
    if (alignment % _File->_PageSize) { return ktl::status::invalid_parameter; }
    return ktl::status::success;
}

KBlockFileStandard::FlushStandard::FlushStandard() = default;
KBlockFileStandard::FlushStandard::~FlushStandard() = default;

void
KBlockFileStandard::FlushStandard::OnStart()
{
    auto status = _File->_Backend.SubmitFlush([this](ktl::StatusCode result) { Complete(result); });
    if (status != ktl::status::pending) { Complete(status); }
}


KBlockFileStandard::TrimStandard::TrimStandard() = default;
KBlockFileStandard::TrimStandard::~TrimStandard() = default;

void
KBlockFileStandard::TrimStandard::Execute()
{
    Complete(_File->_Backend.Trim(_TrimFrom, _TrimToPlusOne));
}


KBlockFileStandard::QueryAllocationsStandard::QueryAllocationsStandard() = default;
KBlockFileStandard::QueryAllocationsStandard::~QueryAllocationsStandard() = default;

void
KBlockFileStandard::QueryAllocationsStandard::Execute()
{
    Complete(_File->_Backend.QueryAllocations(_QueryFrom, _Length, *_Results));
}
