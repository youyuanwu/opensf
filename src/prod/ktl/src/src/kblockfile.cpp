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

#include <cstdint>
#include <ktl.h>

#include "LinuxBlockFile.h"

#include <ktrace.h>
#include <kinstrumentop.h>

import std;
import opensf.os.system;

#if defined(K_UseResumable)
using namespace ktl;
#endif

std::int64_t g_BlockFileNumBytesReceived = 0;
std::int64_t g_BlockFileNumBytesSent = 0;
bool KBlockFile::NoScatterGather = false;
std::int32_t KBlockFile::DisableDiskIo = false;

class KBlockFileStandard : public KBlockFile {

    K_FORCE_SHARED(KBlockFileStandard);
    
    FAILABLE
    KBlockFileStandard(
        /* [in] */ std::wstring&& FileName,
        /* [in] */ CreateDisposition Disposition,
        /* [in] */ CreateOptions Options,
        /* [in] */ bool IsWriteThrough,
        /* [in] */ bool CreateSparseFile,
        /* [in] */ std::uint32_t QueueDepth,
        /* [in] */ std::uint32_t AllocationTag
        );

    public:

        class CreateContext : public KAsyncContextBase, public KThreadPool::WorkItem {

            K_FORCE_SHARED(CreateContext);

            CreateContext(
                /* [in] */ std::wstring_view FileName,
                /* [in] */ bool IsWriteThrough,
                /* [in] */ bool CreateSparseFile,
                /* [in] */ CreateDisposition Disposition,
                /* [in] */ CreateOptions Options,
                /* [in] */ std::uint32_t QueueDepth,
                /* [out] */ KBlockFile::SPtr& File,
                /* [in] */ std::uint32_t AllocationTag
                );

            private:

                void
                Zero(
                    );

                void
                Cleanup(
                    );

                ktl::StatusCode
                Initialize(
                    /* [in] */ std::wstring_view FileName,
                    /* [in] */ bool IsWriteThrough,
                    /* [in] */ bool CreateSparseFile,
                    /* [in] */ CreateDisposition Disposition,
                    /* [in] */ CreateOptions Options,
                    /* [in] */ std::uint32_t QueueDepth,
                    /* [out] */ KBlockFile::SPtr& File,
                    /* [in] */ std::uint32_t AllocationTag
                    );

                void
                OnStart(
                    );

                void
                Execute(
                    );

                friend KBlockFile;
                friend KBlockFileStandard;

                std::wstring _FileName;
                bool _IsWriteThrough;
                bool _CreateSparseFile;
                CreateDisposition _Disposition;
                CreateOptions _Options;
                std::uint32_t _QueueDepth;
                std::uint32_t _AllocationTag;
                KBlockFile::SPtr* _File;
        };

        class SetFileSizeContext : public KAsyncContextBase, public KThreadPool::WorkItem {

            K_FORCE_SHARED(SetFileSizeContext);

            SetFileSizeContext(
                /* [in][out] */ KBlockFileStandard& File,
                /* [in] */ std::uint64_t FileSize
                );

            private:

                void
                Zero(
                    );

                void
                Cleanup(
                    );

                ktl::StatusCode
                Initialize(
                    /* [in][out] */ KBlockFileStandard& File,
                    /* [in] */ std::uint64_t FileSize
                    );

                void
                OnStart(
                    );

                void
                Execute(
                    );

                friend KBlockFileStandard;

                KBlockFileStandard::SPtr _File;
                std::uint64_t _FileSize;

        };

        class SetSystemIoPriorityHintStandard : public SetSystemIoPriorityHintContext, public KThreadPool::WorkItem {

            K_FORCE_SHARED(SetSystemIoPriorityHintStandard);

            SetSystemIoPriorityHintStandard(
                /* [in][out] */ KBlockFileStandard& File
                );

        private:

            void
                Zero(
                );

            void
                Cleanup(
                );

            ktl::StatusCode
                Initialize(
                /* [in][out] */ KBlockFileStandard& File
                );

            void
                OnStart(
                );

            void
                Execute(
                );

            friend KBlockFileStandard;

            KBlockFileStandard::SPtr _File;
            SystemIoPriorityHint _IoPriorityHint;
        };
        
        class EndOfFileStandard : public EndOfFileContext, public KThreadPool::WorkItem {

            K_FORCE_SHARED(EndOfFileStandard);

            EndOfFileStandard(
                /* [in][out] */ KBlockFileStandard& File
                );

        private:

            void
                Zero(
                );

            void
                Cleanup(
                );

            ktl::StatusCode
                Initialize(
                /* [in][out] */ KBlockFileStandard& File
                );

            void
                OnStart(
                );

            void
                Execute(
                );

            friend KBlockFileStandard;

            KBlockFileStandard::SPtr _File;
            enum { SetEndOfFileOperation, GetEndOfFileOperation } _Operation;
            std::int64_t _SetEndOfFile;
            std::int64_t* _GetEndOfFile;
        };

        class TransferStandard : public TransferContext {

            K_FORCE_SHARED(TransferStandard);

            public:

                void InitializeForTransfer(KBlockFileStandard& file, IoPriority priority, TransferType type,
                    std::uint64_t offset, void* buffer, std::uint32_t length,
                    std::optional<std::uint64_t> copyTarget = {});
                void InitializeForTransfer(KBlockFileStandard& file, IoPriority priority, TransferType type,
                    std::uint64_t offset, KIoBuffer& buffer, std::optional<std::uint64_t> copyTarget = {});

            private:

                void
                Zero(
                    );

                void
                Cleanup(
                    );

                ktl::StatusCode
                Initialize(
                    );

                void
                OnStart(
                    );

                void
                OnCancel(
                    );

                void
                OnReuse(
                    );

                ktl::StatusCode
                CheckAlignment(
                    );

                friend class KBlockFileStandard;

                KListEntry ListEntry;
                                
                KBlockFileStandard::SPtr _File;
                IoPriority _Priority;
                TransferType _TransferType;
                bool _IsCopy;
                bool _InQueue;
                std::uint64_t _Offset;
                std::uint64_t _TargetOffset;
                void* _Buffer;
                std::uint32_t _Length;
                KIoBuffer::SPtr _IoBuffer;
                std::uint32_t _RefCount;
                ktl::StatusCode _Status;

                KInstrumentedOperation _InstrumentedOperation;
        };

        class FlushStandard : public FlushContext {

            K_FORCE_SHARED(FlushStandard);

            FlushStandard(
                /* [in] */ KBlockFileStandard& File
                );

            public:

                void
                InitializeForFlush(
                    /* [in][out] */ KBlockFileStandard& File
                    );

            private:

                void
                Zero(
                    );

                void
                Cleanup(
                    );

                ktl::StatusCode
                Initialize(
                    /* [in] */ KBlockFileStandard& File
                    );

                void
                OnStart(
                    );

                void
                OnReuse(
                    );

                static void OnFlushComplete(void* context, ktl::StatusCode status);

                friend class KBlockFileStandard;

                KBlockFileStandard::SPtr _File;

        };

        class TrimStandard : public TrimContext, public KThreadPool::WorkItem {

            K_FORCE_SHARED(TrimStandard);

            TrimStandard(
                /* [in] */ KBlockFileStandard& File
                );

            public:

                void
                InitializeForTrim(
                    /* [in][out] */ KBlockFileStandard& File,
                    /* [in] */ std::uint64_t TrimFrom,
                    /* [in] */ std::uint64_t TrimToPlusOne
                    );

            private:

                void
                Zero(
                    );

                void
                Cleanup(
                    );

                ktl::StatusCode
                Initialize(
                    /* [in] */ KBlockFileStandard& File
                    );

                void
                OnStart(
                    );

                void
                OnReuse(
                    );

                void
                Execute(
                    );

                friend class KBlockFileStandard;

                KBlockFileStandard::SPtr _File;
                std::uint64_t _TrimFrom;
                std::uint64_t _TrimToPlusOne;
        };

        class QueryAllocationsStandard : public QueryAllocationsContext, public KThreadPool::WorkItem {

            K_FORCE_SHARED(QueryAllocationsStandard);

            QueryAllocationsStandard(
                /* [in] */ KBlockFileStandard& File
                );

            public:

                void
                InitializeForQueryAllocations(
                    /* [in][out] */ KBlockFileStandard& File,
                    /* [in] */ std::uint64_t QueryFrom,
                    /* [in] */ std::uint64_t Length,
                    /* [in][out] */ std::vector<AllocatedRange>& Results
                    );

            private:

                void
                Zero(
                    );

                void
                Cleanup(
                    );

                ktl::StatusCode
                Initialize(
                    /* [in] */ KBlockFileStandard& File
                    );

                void
                OnStart(
                    );

                void
                OnReuse(
                    );

                void
                Execute(
                    );

                friend class KBlockFileStandard;

                KBlockFileStandard::SPtr _File;
                std::uint64_t _QueryFrom;
                std::uint64_t _Length;
                std::vector<AllocatedRange>* _Results;
        };

        const wchar_t*
        GetFileName(
            ) override;

        std::uint64_t
        QueryFileSize(
            ) override;

        void
        QueryFileHandle(
            /* [out] */ void*& Handle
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
        
        static ktl::StatusCode AllocateCreateContext(
            /* [out] */ CreateContext*& createContext,
            /* [in] */ std::wstring_view FileName,
            /* [in] */ bool IsWriteThrough,
            /* [in] */ bool IsSparseFile,
            /* [in] */ KBlockFile::CreateDisposition Disposition,
            /* [in] */ CreateOptions Options,
            /* [in] */ std::uint32_t QueueDepth,
            /* [out] */ KBlockFile::SPtr& File,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
            );

        KBlockFile::SystemIoPriorityHint
        GetSystemIoPriorityHint(
            ) override;
        
        ktl::StatusCode
        AllocateSetSystemIoPriorityHint(
            /* [out] */ SetSystemIoPriorityHintContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag
            ) override;

        ktl::StatusCode
        SetSystemIoPriorityHint(
            /* [in] */ SystemIoPriorityHint IoPriorityHint,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL,
            /* [in][optional] */ SetSystemIoPriorityHintContext* Async = NULL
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
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL,
            /* [in][optional] */ EndOfFileContext* Async = NULL
            ) override ;

#if defined(K_UseResumable)
        Awaitable<ktl::StatusCode>
        SetEndOfFileAsync(
            /* [in] */ std::int64_t EndOfFile,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL,
            /* [in][optional] */ EndOfFileContext* Async = NULL
            ) override;
#endif

        ktl::StatusCode
        GetEndOfFile(
            /* [out] */ std::int64_t& EndOfFile,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL,
            /* [in][optional] */ EndOfFileContext* Async = NULL
            ) override ;

#if defined(K_UseResumable)
        Awaitable<ktl::StatusCode>
        GetEndOfFileAsync(
            /* [out] */ std::int64_t& EndOfFile,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL,
            /* [in][optional] */ EndOfFileContext* Async = NULL
            ) override;
#endif

        ktl::StatusCode
        SetFileSize(
            /* [in] */ std::uint64_t FileSize,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync
            ) override;

#if defined(K_UseResumable)
        Awaitable<ktl::StatusCode>
        SetFileSizeAsync(
            /* [in] */ std::uint64_t FileSize,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync
            ) override;
#endif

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

#if defined(K_UseResumable)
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
#endif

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

#if defined(K_UseResumable)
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
#endif
        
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
            );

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
            );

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

#if defined(K_UseResumable)
        ktl::Awaitable<ktl::StatusCode>
        FlushAsync(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ FlushContext* Async
            ) override;
#endif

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

#if defined(K_UseResumable)
        Awaitable<ktl::StatusCode>
        TrimAsync(
            /* [in] */ std::uint64_t TrimFrom,
            /* [in] */ std::uint64_t TrimToPlusOne,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL,
            /* [in][optional] */ TrimContext* Async = NULL
            ) override;
#endif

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

#if defined(K_UseResumable)
        Awaitable<ktl::StatusCode>
        QueryAllocationsAsync(
            /* [in] */ std::uint64_t QueryFrom,
            /* [in] */ std::uint64_t Length,
            /* [in][out] */ std::vector<AllocatedRange>& Results,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ QueryAllocationsContext* Async
            ) override;
#endif
        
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

        // A packet can batch adjacent transfers, and a transfer can span packets.
        // Each packet holds one reference per transfer, not one per buffer.
        static constexpr auto MaxIoSize = ktl::LinuxBlockFile::MaxIoSize;
        static constexpr auto MaxBlocksPerIo = ktl::LinuxBlockFile::MaxBuffers;

        struct IoPacket {
            IoPacket* Next;
            KBlockFileStandard* File;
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
            KNodeList<TransferStandard> Queue{FIELD_OFFSET(TransferStandard, ListEntry)};
            TransferStandard* Current = nullptr;
            std::uint32_t Offset = 0;
            std::span<std::byte> Remaining;
            KIoBufferElement* NextElement = nullptr;

            bool IsEmpty() const { return !Current && Queue.IsEmpty(); }
            void StartRequest();
            std::span<std::byte> TakeBuffer(std::uint32_t limit);
        };

        void
        Zero(
            );

        void
        Cleanup(
            );

        ktl::StatusCode
        Initialize(
            /* [in] */ CreateDisposition Disposition,
            /* [in] */ CreateOptions Options,
            /* [in] */ bool IsWriteThrough,
            /* [in] */ bool CreateSparseFile,
            /* [in] */ std::uint32_t AllocationTag
            );

        void DispatchIoPackets(std::unique_lock<std::mutex> lock, IoPacket* completed = nullptr,
                               ktl::StatusCode status = ktl::status::success);
        void RetireIoPacket(IoPacket* packet, ktl::StatusCode status, KNodeList<TransferStandard>& ready);

        bool FillIoPacket(IoPacket* packet);
        ktl::StatusCode SendIoPacket(IoPacket* packet);
        static void CompleteIoPacket(void* context, ktl::StatusCode status);

        std::mutex _QueueLock;
        ktl::LinuxBlockFile _Backend;
        std::uint32_t _QueueDepth;
        std::wstring _FileName;
        bool _IsWriteThrough;
        bool _IsSparseFile;
        bool _IsReadOnlyFile;
        std::uint64_t _FileSize;
        std::uint32_t _PageSize;
        RequestQueue _Foreground;
        RequestQueue _Background;
        IoPacket* _FreePackets = nullptr;
        std::uint32_t _NumForegroundIoPacketsOutstanding;
        std::uint32_t _NumBackgroundIoPacketsOutstanding;
        std::uint32_t _MaxBackground;
        SystemIoPriorityHint _IoPriorityHint;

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

ktl::StatusCode KBlockFileStandard::AllocateCreateContext(
    /* [out] */ KBlockFileStandard::CreateContext*& createContext,
    /* [in] */ std::wstring_view FileName,
    /* [in] */ bool IsWriteThrough,
    /* [in] */ bool IsSparseFile,
    /* [in] */ KBlockFile::CreateDisposition Disposition,
    /* [in] */ CreateOptions Options,
    /* [in] */ std::uint32_t QueueDepth,
    /* [out] */ KBlockFile::SPtr& File,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    KBlockFileStandard::CreateContext* context;
    ktl::StatusCode status;

    context = _new(KTL_TAG_FILE, Allocator) CreateContext(
        FileName,
        IsWriteThrough,
        IsSparseFile,
        Disposition,
        Options,
        QueueDepth,
        File,
        AllocationTag);

    if (!context)
    {
        return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status))
    {
        _delete(context);
        return status;
    }

    createContext = context;
    return ktl::status::success;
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
    KBlockFileStandard::CreateContext* context;
    auto status = KBlockFileStandard::AllocateCreateContext(context, FileName, IsWriteThrough, false,
        Disposition, Options, QueueDepth, File, Allocator, AllocationTag);
    if (!ktl::status::succeeded(status)) { return status; }
    context->Start(ParentAsync, Completion);
    return ktl::status::pending;
}

ktl::Awaitable<ktl::StatusCode> KBlockFile::CreateAsync(
    /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
    /* [in] */ CreateOptions Options, /* [in] */ std::uint32_t QueueDepth,
    /* [out] */ KBlockFile::SPtr& File,
    /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag)
{
    KBlockFileStandard::CreateContext* context;
    auto status = KBlockFileStandard::AllocateCreateContext(context, FileName, IsWriteThrough, false,
        Disposition, Options, QueueDepth, File, Allocator, AllocationTag);
    if (!ktl::status::succeeded(status)) { co_return status; }
    KBlockFileStandard::CreateContext::SPtr owner = context;
    ktl::kasync::InplaceStartAwaiter awaiter(*owner, ParentAsync, nullptr);
    co_return co_await awaiter;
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
    KBlockFileStandard::CreateContext* context;
    auto status = KBlockFileStandard::AllocateCreateContext(context, FileName, IsWriteThrough, true,
        Disposition, Options, QueueDepth, File, Allocator, AllocationTag);
    if (!ktl::status::succeeded(status)) { return status; }
    context->Start(ParentAsync, Completion);
    return ktl::status::pending;
}

ktl::Awaitable<ktl::StatusCode> KBlockFile::CreateSparseFileAsync(
    /* [in] */ std::wstring_view FileName, /* [in] */ bool IsWriteThrough, /* [in] */ CreateDisposition Disposition,
    /* [in] */ CreateOptions Options, /* [in] */ std::uint32_t QueueDepth,
    /* [out] */ KBlockFile::SPtr& File,
    /* [in][optional] */ KAsyncContextBase* ParentAsync, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag)
{
    KBlockFileStandard::CreateContext* context;
    auto status = KBlockFileStandard::AllocateCreateContext(context, FileName, IsWriteThrough, true,
        Disposition, Options, QueueDepth, File, Allocator, AllocationTag);
    if (!ktl::status::succeeded(status)) { co_return status; }
    KBlockFileStandard::CreateContext::SPtr owner = context;
    ktl::kasync::InplaceStartAwaiter awaiter(*owner, ParentAsync, nullptr);
    co_return co_await awaiter;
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

KBlockFileStandard::~KBlockFileStandard(
    )
{
    Cleanup();
}

KBlockFileStandard::KBlockFileStandard(
    /* [in] */ std::wstring&& FileName,
    /* [in] */ CreateDisposition Disposition,
    /* [in] */ CreateOptions Options,
    /* [in] */ bool IsWriteThrough,
    /* [in] */ bool CreateSparseFile,
    /* [in] */ std::uint32_t QueueDepth,
    /* [in] */ std::uint32_t AllocationTag
    ) : _QueueDepth(QueueDepth),
        _FileName(std::move(FileName))
{
    Zero();
    SetConstructorStatus(Initialize(Disposition, Options, IsWriteThrough, CreateSparseFile, AllocationTag));
}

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

void
KBlockFileStandard::QueryFileHandle(
    /* [out] */ void*& Handle
    )
{
    Handle = _Backend.QueryFileHandle();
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
        KTraceFailedAsyncRequest(ktl::status::invalid_parameter, NULL, (std::uint64_t)this, 0);
        return(ktl::status::invalid_parameter);
    }
    
    if (!_IsSparseFile && !_Backend.IsOpen()) { return ktl::status::invalid_handle; }
    _IsSparseFile = true;
    return ktl::status::success;
}

KBlockFile::SystemIoPriorityHint
KBlockFileStandard::GetSystemIoPriorityHint(
    )

/*++

Routine Description:

    This routine returns the system io priority hint being set

Arguments:

    None.

Return Value:

    System IO priority hint

--*/

{
    return _IoPriorityHint;
}



ktl::StatusCode
KBlockFileStandard::SetFileSize(
    /* [in] */ std::uint64_t FileSize,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync
    )

/*++

Routine Description:

    This routine will trigger an asynchronous set file size action on the file.

Arguments:

    FileSize    - Supplies the file size.

    Completion  - Supplies the completion.

    ParentAsync - Supplies the parent async.

Return Value:

    NTSTATUS

--*/

{
    KBlockFileStandard::SetFileSizeContext* context;
    ktl::StatusCode status;

    if (_IsReadOnlyFile)
    {
        return ktl::status::access_denied;
    }
        
    context = _new(KTL_TAG_FILE, GetThisAllocator()) KBlockFileStandard::SetFileSizeContext(*this, FileSize);

    if (!context) {
        return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        _delete(context);
        return status;
    }

    context->Start(ParentAsync, Completion);

    return ktl::status::pending;
}

#if defined(K_UseResumable)
Awaitable<ktl::StatusCode>
KBlockFileStandard::SetFileSizeAsync(
    /* [in] */ std::uint64_t FileSize,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync)
{
    KBlockFileStandard::SetFileSizeContext::SPtr context;
    ktl::StatusCode status;

    if (_IsReadOnlyFile)
    {
        co_return ktl::status::access_denied;
    }   
    
    context = _new(KTL_TAG_FILE, GetThisAllocator()) KBlockFileStandard::SetFileSizeContext(*this, FileSize);

    if (!context) {
        co_return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        co_return status;
    }

    ktl::kasync::StartAwaiter::SPtr awaiter;

    status = ktl::kasync::StartAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *context,
        awaiter,
        ParentAsync,
        nullptr);

    if (!ktl::status::succeeded(status)) {
        co_return status;
    }

    status = co_await *awaiter;
    co_return status;
}
#endif

ktl::StatusCode
KBlockFileStandard::AllocateSetSystemIoPriorityHint(
    /* [out] */ SetSystemIoPriorityHintContext::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine allocates a new QueryAllocations context.

Arguments:

    Async           - Returns the newly allocated SetSystemIoPriorityHint context.

    AllocationTag   - Supplies the allocation tag.

Return Value:

    NTSTATUS

--*/

{
    SetSystemIoPriorityHintStandard* setSystemIoPriorityHint;
    ktl::StatusCode status;

    setSystemIoPriorityHint = _new(AllocationTag, GetThisAllocator()) SetSystemIoPriorityHintStandard(*this);

    if (! setSystemIoPriorityHint) {
        return ktl::status::insufficient_resources;
    }

    status = setSystemIoPriorityHint->Status();

    if (! ktl::status::succeeded(status)) {
        _delete(setSystemIoPriorityHint);
        return status;
    }

    Async = setSystemIoPriorityHint;

    return ktl::status::success;
}

ktl::StatusCode
KBlockFileStandard::SetSystemIoPriorityHint(
    /* [in] */ SystemIoPriorityHint IoPriorityHint,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ SetSystemIoPriorityHintContext* Async
)

/*++

Routine Description:

This routine will trigger an asynchronous set file size action on the file.

Arguments:

    IoPriorityHint    - Supplies the priority hint for IO associated with the KBlockFile

    Completion  - Supplies the completion.

    ParentAsync - Supplies the parent async.

Return Value:

NTSTATUS

--*/

{
    KBlockFileStandard::SetSystemIoPriorityHintStandard* context;
    ktl::StatusCode status;

    if (Async) {
        context = (SetSystemIoPriorityHintStandard*) Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    } else {
        context = _new(KTL_TAG_FILE, GetThisAllocator()) KBlockFileStandard::SetSystemIoPriorityHintStandard(*this);
    }

    if (!context) {
        return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        _delete(context);
        return status;
    }

    context->_IoPriorityHint = IoPriorityHint;
    context->Start(ParentAsync, Completion);

    return ktl::status::pending;
}



ktl::StatusCode
KBlockFileStandard::AllocateEndOfFileContext(
    /* [out] */ EndOfFileContext::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine allocates a new EndOfFile context used for setting and
    getting the end of file value.

Arguments:

    Async           - Returns the newly allocated QueryAllocations context.

    AllocationTag   - Supplies the allocation tag.

Return Value:

    NTSTATUS

--*/

{
    EndOfFileStandard* endOfFile;
    ktl::StatusCode status;

    endOfFile = _new(AllocationTag, GetThisAllocator()) EndOfFileStandard(*this);

    if (! endOfFile) {
        return ktl::status::insufficient_resources;
    }

    status = endOfFile->Status();

    if (! ktl::status::succeeded(status)) {
        _delete(endOfFile);
        return status;
    }

    Async = endOfFile;

    return ktl::status::success;
}

ktl::StatusCode
KBlockFileStandard::SetEndOfFile(
    /* [in] */ std::int64_t EndOfFile,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ EndOfFileContext* Async
)
/*++

Routine Description:

    This routine will set the end of file metadata.

Arguments:

    EndOfFile   - Supplies the new end of file value

    Completion  - Supplies the completion.

    ParentAsync - Supplies the parent async.

Return Value:

NTSTATUS

--*/

{
    KBlockFileStandard::EndOfFileStandard* context;
    ktl::StatusCode status;

    if (_IsReadOnlyFile)
    {
        return ktl::status::access_denied;
    }
        
    if (Async) {
        context = (EndOfFileStandard*) Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    } else {
        context = _new(KTL_TAG_FILE, GetThisAllocator()) KBlockFileStandard::EndOfFileStandard(*this);
    }

    if (!context) {
        return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        _delete(context);
        return status;
    }

    context->_SetEndOfFile = EndOfFile;
    context->_GetEndOfFile = NULL;
    context->_Operation = KBlockFileStandard::EndOfFileStandard::SetEndOfFileOperation;
    context->Start(ParentAsync, Completion);

    return ktl::status::pending;
}

#if defined(K_UseResumable)
Awaitable<ktl::StatusCode>
KBlockFileStandard::SetEndOfFileAsync(
    /* [in] */ std::int64_t EndOfFile,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ EndOfFileContext* Async
)
{
    KBlockFileStandard::EndOfFileStandard::SPtr context;
    ktl::StatusCode status;

    if (_IsReadOnlyFile)
    {
        co_return ktl::status::access_denied;
    }
        
    if (Async) {
        context = (EndOfFileStandard*)Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    }
    else {
        context = _new(KTL_TAG_FILE, GetThisAllocator()) KBlockFileStandard::EndOfFileStandard(*this);
    }

    if (!context) {
        co_return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        co_return status;
    }

    context->_SetEndOfFile = EndOfFile;
    context->_GetEndOfFile = NULL;
    context->_Operation = KBlockFileStandard::EndOfFileStandard::SetEndOfFileOperation;

    ktl::kasync::StartAwaiter::SPtr awaiter;

    status = ktl::kasync::StartAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *context,
        awaiter,
        ParentAsync,
        nullptr);

    if (!ktl::status::succeeded(status))
    {
        co_return{ status };
    }

    status = co_await *awaiter;
    co_return status;
}
#endif

ktl::StatusCode
KBlockFileStandard::GetEndOfFile(
    /* [in] */ std::int64_t& EndOfFile,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ EndOfFileContext* Async
)
/*++

Routine Description:

    This routine will get the end of file metadata.

Arguments:

    EndOfFile   - Returns the current end of file value

    Completion  - Supplies the completion.

    ParentAsync - Supplies the parent async.

Return Value:

NTSTATUS

--*/

{
    KBlockFileStandard::EndOfFileStandard::SPtr context;
    ktl::StatusCode status;

    if (Async) {
        context = (EndOfFileStandard*) Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    } else {
        context = _new(KTL_TAG_FILE, GetThisAllocator()) KBlockFileStandard::EndOfFileStandard(*this);
    }

    if (!context) {
        return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        return status;
    }

    context->_SetEndOfFile = 0;
    context->_GetEndOfFile = &EndOfFile;
    context->_Operation = KBlockFileStandard::EndOfFileStandard::GetEndOfFileOperation;
    context->Start(ParentAsync, Completion);

    return ktl::status::pending;
}

#if defined(K_UseResumable)
Awaitable<ktl::StatusCode>
KBlockFileStandard::GetEndOfFileAsync(
    /* [in] */ std::int64_t& EndOfFile,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ EndOfFileContext* Async
)
/*++

Routine Description:

This routine will get the end of file metadata.

Arguments:

EndOfFile   - Returns the current end of file value

ParentAsync - Supplies the parent async.

Return Value:

NTSTATUS

--*/

{
    KBlockFileStandard::EndOfFileStandard::SPtr context;
    ktl::StatusCode status;

    if (Async) {
        context = (EndOfFileStandard*)Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    }
    else {
        context = _new(KTL_TAG_FILE, GetThisAllocator()) KBlockFileStandard::EndOfFileStandard(*this);
    }

    if (!context) {
        co_return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        co_return status;
    }

    context->_SetEndOfFile = 0;
    context->_GetEndOfFile = &EndOfFile;
    context->_Operation = KBlockFileStandard::EndOfFileStandard::GetEndOfFileOperation;

    ktl::kasync::StartAwaiter::SPtr awaiter;

    status = ktl::kasync::StartAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *context,
        awaiter,
        ParentAsync,
        nullptr);

    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    status = co_await *awaiter;
    co_return status;
}
#endif

ktl::StatusCode
KBlockFileStandard::AllocateTransfer(
    /* [out] */ TransferContext::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine allocates a transfer context.

Arguments:

    Async           - Returns the newly allocated transfer context.

    AllocationTag   - Supplies the allocation tag.

Return Value:

    NTSTATUS

--*/

{
    TransferStandard* transfer;
    ktl::StatusCode status;

    transfer = _new(AllocationTag, GetThisAllocator()) TransferStandard;

    if (!transfer) {
        return ktl::status::insufficient_resources;
    }

    status = transfer->Status();

    if (!ktl::status::succeeded(status)) {
        _delete(transfer);
        return status;
    }

    Async = transfer;

    return ktl::status::success;
}

ktl::StatusCode
KBlockFileStandard::Transfer(
    /* [in] */ IoPriority Priority,
    /* [in] */ TransferType Type,
    /* [in] */ std::uint64_t Offset,
    /* [in][byte_count(Length)] */ void* Buffer,
    /* [in] */ std::uint32_t Length,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ TransferContext* Async
    )

/*++

Routine Description:

    This routine will start a new transfer.

Arguments:

    Priority    - Supplies the IO priority.

    Type        - Supplies whether this is a write or a read.

    Offset      - Supplies the byte offset of the IO.

    Buffer      - Supplies the buffer.

    Length      - Supplies the length.

    Completion  - Supplies the completion routine.

    ParentAsync - Supplies, optionally, the parent async to use to synchronize the completion.

    Async       - Supplies, optionally, a previously allocated async to use for this transfer request.

Return Value:

    STATUS_PENDING                  - The given completion routine will be called when the request is complete.

    STATUS_INSUFFICIENT_RESOURCES   - Insufficient memory.

--*/

{
    ktl::StatusCode status;

    status = Transfer(Priority,
                      KBlockFile::SystemIoPriorityHint::eNotDefined,
                      Type,
                      Offset,
                      Buffer,
                      Length,
                      Completion,
                      ParentAsync,
                      Async);
    return(status);
}

ktl::StatusCode
KBlockFileStandard::Transfer(
    /* [in] */ IoPriority Priority,
    /* [in] */ KBlockFile::SystemIoPriorityHint,
    /* [in] */ TransferType Type,
    /* [in] */ std::uint64_t Offset,
    /* [in][byte_count(Length)] */ void* Buffer,
    /* [in] */ std::uint32_t Length,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ TransferContext* Async
    )

/*++

Routine Description:

    This routine will start a new transfer.

Arguments:

    Priority    - Supplies the IO priority.

    Type        - Supplies whether this is a write or a read.

    Offset      - Supplies the byte offset of the IO.

    Buffer      - Supplies the buffer.

    Length      - Supplies the length.

    Completion  - Supplies the completion routine.

    ParentAsync - Supplies, optionally, the parent async to use to synchronize the completion.

    Async       - Supplies, optionally, a previously allocated async to use for this transfer request.

Return Value:

    STATUS_PENDING                  - The given completion routine will be called when the request is complete.

    STATUS_INSUFFICIENT_RESOURCES   - Insufficient memory.

--*/

{
    TransferStandard* context;
    ktl::StatusCode status;

    if ((_IsReadOnlyFile) &&
        (Type == KBlockFile::TransferType::eWrite))
    {
        return(ktl::status::access_denied);
    }
            
    if (Async) {
        context = (TransferStandard*) Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    } else {
        context = _new(KTL_TAG_FILE, GetThisAllocator()) TransferStandard;
    }

    if (!context) {
        KInvariant(false);
        return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        if (context != Async) {
            _delete(context);
        }
        
        KInvariant(status != ktl::status::insufficient_resources);
        
        return status;
    }

    std::atomic_ref(g_BlockFileNumBytesReceived).fetch_add(Length);

    context->InitializeForTransfer(*this, Priority, Type, Offset, Buffer, Length);

    context->Start(ParentAsync, Completion);

    return ktl::status::pending;
}

#if defined(K_UseResumable)
Awaitable<ktl::StatusCode>
KBlockFileStandard::TransferAsync(
    /* [in] */ IoPriority Priority,
    /* [in] */ KBlockFile::SystemIoPriorityHint,
    /* [in] */ TransferType Type,
    /* [in] */ std::uint64_t Offset,
    /* [in][byte_count(Length)] */ void* Buffer,
    /* [in] */ std::uint32_t Length,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL,
    /* [in][optional] */ TransferContext* Async = NULL
)
{
    ktl::StatusCode status;
    TransferStandard::SPtr context;

    if (Async) {
        context = (TransferStandard*)Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    }
    else {
        context = _new(KTL_TAG_FILE, GetThisAllocator()) TransferStandard;
    }

    if (!context) {
        co_return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        co_return status;
    }

    std::atomic_ref(g_BlockFileNumBytesReceived).fetch_add(Length);

    context->InitializeForTransfer(*this, Priority, Type, Offset, Buffer, Length);

    ktl::kasync::StartAwaiter::SPtr awaiter;

    status = ktl::kasync::StartAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *context,
        awaiter,
        ParentAsync,
        nullptr);

    if (!ktl::status::succeeded(status))
    {
        co_return{ status };
    }

    status = co_await *awaiter;
    co_return status;
}
#endif

#if defined(K_UseResumable)
Awaitable<ktl::StatusCode>
KBlockFileStandard::TransferAsync(
    /* [in] */ IoPriority Priority,
    /* [in] */ KBlockFile::SystemIoPriorityHint,
    /* [in] */ TransferType Type,
    /* [in] */ std::uint64_t Offset,
    /* [in] */ KIoBuffer& IoBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL,
    /* [in][optional] */ TransferContext* Async = NULL
)
{
    ktl::StatusCode status;
    TransferStandard::SPtr context;

    if ((_IsReadOnlyFile) &&
        (Type == KBlockFile::TransferType::eWrite))
    {
        co_return ktl::status::access_denied;
    }
            
    if (Async) {
        context = (TransferStandard*)Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    }
    else {
        context = _new(KTL_TAG_FILE, GetThisAllocator()) TransferStandard;
    }

    if (!context) {
        co_return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        co_return status;
    }

    std::atomic_ref(g_BlockFileNumBytesReceived).fetch_add(IoBuffer.QuerySize());

    context->InitializeForTransfer(*this, Priority, Type, Offset, IoBuffer);

    ktl::kasync::StartAwaiter::SPtr awaiter;

    status = ktl::kasync::StartAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *context,
        awaiter,
        ParentAsync,
        nullptr);

    if (!ktl::status::succeeded(status))
    {
        co_return{ status };
    }

    status = co_await *awaiter;
    co_return status;
}
#endif

ktl::StatusCode
KBlockFileStandard::Transfer(
    /* [in] */ IoPriority Priority,
    /* [in] */ TransferType Type,
    /* [in] */ std::uint64_t Offset,
    /* [in] */ KIoBuffer& IoBuffer,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ TransferContext* Async
    )

/*++

Routine Description:

    This routine will start a new transfer.

Arguments:

    Priority    - Supplies the IO priority.

    Type        - Supplies whether this is a write or a read.

    Offset      - Supplies the byte offset of the IO.

    IoBuffer    - Supplies the IO buffer.

    Completion  - Supplies the completion routine.

    ParentAsync - Supplies, optionally, the parent async to use to synchronize the completion.

    Async       - Supplies, optionally, a previously allocated async to use for this transfer request.

Return Value:

    STATUS_PENDING                  - The given completion routine will be called when the request is complete.

    STATUS_INSUFFICIENT_RESOURCES   - Insufficient memory.

--*/

{
    ktl::StatusCode status;

    status = Transfer(Priority,
                      KBlockFile::SystemIoPriorityHint::eNotDefined,
                      Type,
                      Offset,
                      IoBuffer,
                      Completion,
                      ParentAsync,
                      Async);

    return(status);
}
ktl::StatusCode
KBlockFileStandard::Transfer(
    /* [in] */ IoPriority Priority,
    /* [in] */ KBlockFile::SystemIoPriorityHint,
    /* [in] */ TransferType Type,
    /* [in] */ std::uint64_t Offset,
    /* [in] */ KIoBuffer& IoBuffer,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ TransferContext* Async
    )

/*++

Routine Description:

    This routine will start a new transfer.

Arguments:

    Priority    - Supplies the IO priority.

    IoPriorityHint - Supplies the system IO priority hint

    Type        - Supplies whether this is a write or a read.

    Offset      - Supplies the byte offset of the IO.

    IoBuffer    - Supplies the IO buffer.

    Completion  - Supplies the completion routine.

    ParentAsync - Supplies, optionally, the parent async to use to synchronize the completion.

    Async       - Supplies, optionally, a previously allocated async to use for this transfer request.

Return Value:

    STATUS_PENDING                  - The given completion routine will be called when the request is complete.

    STATUS_INSUFFICIENT_RESOURCES   - Insufficient memory.

--*/

{
    TransferStandard* context;
    ktl::StatusCode status;

    if ((_IsReadOnlyFile) &&
        (Type == KBlockFile::TransferType::eWrite))
    {
        return(ktl::status::access_denied);
    }
                
    if (Async) {
        context = (TransferStandard*) Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    } else {
        context = _new(KTL_TAG_FILE, GetThisAllocator()) TransferStandard;
    }

    if (!context) {
        return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        if (context != Async) {
            _delete(context);
        }
        return status;
    }

    std::atomic_ref(g_BlockFileNumBytesReceived).fetch_add(IoBuffer.QuerySize());

    context->InitializeForTransfer(*this, Priority, Type, Offset, IoBuffer);

    context->Start(ParentAsync, Completion);

    return ktl::status::pending;
}

ktl::StatusCode
KBlockFileStandard::Copy(
    /* [in] */ IoPriority Priority,
    /* [in] */ std::uint64_t SourceOffset,
    /* [in] */ std::uint64_t TargetOffset,
    /* [in][byte_count(Length)] */ void* Buffer,
    /* [in] */ std::uint32_t Length,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ TransferContext* Async
    )

/*++

Routine Description:

    This routine will start a new copy operation.

Arguments:

    Priority        - Supplies the IO priority.

    SourceOffset    - Supplies the source byte offset of the copy.

    TargetOffset    - Supplies the target byte offset of the copy.

    Buffer          - Supplies the buffer.

    Length          - Supplies the length, in bytes, of the copy.

    Completion      - Supplies the completion routine.

    ParentAsync     - Supplies, optionally, the parent async to use to synchronize the completion.

    Async           - Supplies, optionally, a previously allocated async to use for this transfer request.

Return Value:

    STATUS_PENDING                  - The given completion routine will be called when the request is complete.

    STATUS_INSUFFICIENT_RESOURCES   - Insufficient memory.

--*/

{
    ktl::StatusCode status;

    status = Copy(Priority,
                  KBlockFile::SystemIoPriorityHint::eNotDefined,
                  SourceOffset,
                  TargetOffset,
                  Buffer,
                  Length,
                  Completion,
                  ParentAsync,
                  Async);

    return(status);
}
ktl::StatusCode
KBlockFileStandard::Copy(
    /* [in] */ IoPriority Priority,
    /* [in] */ KBlockFile::SystemIoPriorityHint,
    /* [in] */ std::uint64_t SourceOffset,
    /* [in] */ std::uint64_t TargetOffset,
    /* [in][byte_count(Length)] */ void* Buffer,
    /* [in] */ std::uint32_t Length,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ TransferContext* Async
    )

/*++

Routine Description:

    This routine will start a new copy operation.

Arguments:

    Priority        - Supplies the IO priority.

    IoPriorityHint  - Supplies the system IO priority hint

    SourceOffset    - Supplies the source byte offset of the copy.

    TargetOffset    - Supplies the target byte offset of the copy.

    Buffer          - Supplies the buffer.

    Length          - Supplies the length, in bytes, of the copy.

    Completion      - Supplies the completion routine.

    ParentAsync     - Supplies, optionally, the parent async to use to synchronize the completion.

    Async           - Supplies, optionally, a previously allocated async to use for this transfer request.

Return Value:

    STATUS_PENDING                  - The given completion routine will be called when the request is complete.

    STATUS_INSUFFICIENT_RESOURCES   - Insufficient memory.

--*/

{
    TransferStandard* context;
    ktl::StatusCode status;

    if (_IsReadOnlyFile)
    {
        return(ktl::status::access_denied);
    }
                
    if (Async) {
        context = (TransferStandard*) Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    } else {
        context = _new(KTL_TAG_FILE, GetThisAllocator()) TransferStandard;
    }

    if (!context) {
        return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        if (context != Async) {
            _delete(context);
        }
        return status;
    }

    std::atomic_ref(g_BlockFileNumBytesReceived).fetch_add(2*Length);

    context->InitializeForTransfer(*this, Priority, eRead, SourceOffset, Buffer, Length, TargetOffset);

    context->Start(ParentAsync, Completion);

    return ktl::status::pending;
}

ktl::StatusCode
KBlockFileStandard::Copy(
    /* [in] */ IoPriority Priority,
    /* [in] */ std::uint64_t SourceOffset,
    /* [in] */ std::uint64_t TargetOffset,
    /* [in] */ KIoBuffer& IoBuffer,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ TransferContext* Async
    )

/*++

Routine Description:

    This routine will start a new copy operation.

Arguments:

    Priority        - Supplies the IO priority.

    SourceOffset    - Supplies the source byte offset of the copy.

    TargetOffset    - Supplies the target byte offset of the copy.

    IoBuffer        - Supplies the IO buffer.

    Completion      - Supplies the completion routine.

    ParentAsync     - Supplies, optionally, the parent async to use to synchronize the completion.

    Async           - Supplies, optionally, a previously allocated async to use for this transfer request.

Return Value:

    STATUS_PENDING                  - The given completion routine will be called when the request is complete.

    STATUS_INSUFFICIENT_RESOURCES   - Insufficient memory.

--*/

{
    ktl::StatusCode status;

    status = Copy(Priority,
                  KBlockFile::SystemIoPriorityHint::eNotDefined,
                  SourceOffset,
                  TargetOffset,
                  IoBuffer,
                  Completion,
                  ParentAsync,
                  Async);

    return(status);
}

ktl::StatusCode
KBlockFileStandard::Copy(
    /* [in] */ IoPriority Priority,
    /* [in] */ KBlockFile::SystemIoPriorityHint,
    /* [in] */ std::uint64_t SourceOffset,
    /* [in] */ std::uint64_t TargetOffset,
    /* [in] */ KIoBuffer& IoBuffer,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ TransferContext* Async
    )

/*++

Routine Description:

    This routine will start a new copy operation.

Arguments:

    Priority        - Supplies the IO priority.

    IoPriorityHint  - Supplies the system IO priority hint

    SourceOffset    - Supplies the source byte offset of the copy.

    TargetOffset    - Supplies the target byte offset of the copy.

    IoBuffer        - Supplies the IO buffer.

    Completion      - Supplies the completion routine.

    ParentAsync     - Supplies, optionally, the parent async to use to synchronize the completion.

    Async           - Supplies, optionally, a previously allocated async to use for this transfer request.

Return Value:

    STATUS_PENDING                  - The given completion routine will be called when the request is complete.

    STATUS_INSUFFICIENT_RESOURCES   - Insufficient memory.

--*/

{
    TransferStandard* context;
    ktl::StatusCode status;

    if (_IsReadOnlyFile)
    {
        return(ktl::status::access_denied);
    }
                
    if (Async) {
        context = (TransferStandard*) Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    } else {
        context = _new(KTL_TAG_FILE, GetThisAllocator()) TransferStandard;
    }

    if (!context) {
        return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        if (context != Async) {
            _delete(context);
        }
        return status;
    }

    std::atomic_ref(g_BlockFileNumBytesReceived).fetch_add(2*IoBuffer.QuerySize());

    context->InitializeForTransfer(*this, Priority, eRead, SourceOffset, IoBuffer, TargetOffset);

    context->Start(ParentAsync, Completion);

    return ktl::status::pending;
}

ktl::StatusCode
KBlockFileStandard::AllocateFlush(
    /* [out] */ FlushContext::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine allocates a new flush context.

Arguments:

    Async           - Returns the newly allocated flush context.

    AllocationTag   - Supplies the allocation tag.

Return Value:

    NTSTATUS

--*/

{
    FlushStandard* flush;
    ktl::StatusCode status;

    flush = _new(AllocationTag, GetThisAllocator()) FlushStandard(*this);

    if (!flush) {
        return ktl::status::insufficient_resources;
    }

    status = flush->Status();

    if (!ktl::status::succeeded(status)) {
        _delete(flush);
        return status;
    }

    Async = flush;

    return ktl::status::success;
}


ktl::StatusCode
KBlockFileStandard::Flush(
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ FlushContext* Async
    )

/*++

Routine Description:

    This routine will start an asynchronous flush operation.

Arguments:

    Completion  - Supplies the completion to be called once the flush is complete.

    ParentAsync - Supplies, optionally, the parent async to use to synchronize the completion.

    Async       - Supplies, optionally, a previously allocated async to use for this flush request.

Return Value:

    STATUS_PENDING                  - The given completion routine will be called when the request is complete.

    STATUS_INSUFFICIENT_RESOURCES   - Insufficient memory.

--*/

{
    FlushStandard* context;
    ktl::StatusCode status;

    if (_IsReadOnlyFile)
    {
        return(ktl::status::access_denied);
    }
                
    if (Async) {
        context = (FlushStandard*) Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    } else {
        context = _new(KTL_TAG_FILE, GetThisAllocator()) FlushStandard(*this);
    }

    if (!context) {
        return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        if (context != Async) {
            _delete(context);
        }
        return status;
    }

    context->InitializeForFlush(*this);

    context->Start(ParentAsync, Completion);

    return ktl::status::pending;
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KBlockFileStandard::FlushAsync(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ FlushContext* Async
    )
{
    FlushStandard* context;
    ktl::StatusCode status;

    if (_IsReadOnlyFile)
    {
        co_return ktl::status::access_denied;
    }
                
    if (Async) {
        context = (FlushStandard*)Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    }
    else {
        context = _new(KTL_TAG_FILE, GetThisAllocator()) FlushStandard(*this);
    }

    if (!context) {
        co_return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        if (context != Async) {
            _delete(context);
        }
        co_return status;
    }

    context->InitializeForFlush(*this);

    ktl::kasync::StartAwaiter::SPtr awaiter;
    status = ktl::kasync::StartAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *context,
        awaiter,
        ParentAsync,
        nullptr);

    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    status = co_await *awaiter;
    co_return status;
}
#endif


ktl::StatusCode
KBlockFileStandard::AllocateTrim(
    /* [out] */ TrimContext::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine allocates a new Trim context.

Arguments:

    Async           - Returns the newly allocated Trim context.

    AllocationTag   - Supplies the allocation tag.

Return Value:

    NTSTATUS

--*/

{
    if (! _IsSparseFile)
    {
        return ktl::status::not_supported;
    }

    TrimStandard* trim;
    ktl::StatusCode status;

    trim = _new(AllocationTag, GetThisAllocator()) TrimStandard(*this);

    if (!trim) {
        return ktl::status::insufficient_resources;
    }

    status = trim->Status();

    if (!ktl::status::succeeded(status)) {
        _delete(trim);
        return status;
    }

    Async = trim;

    return ktl::status::success;
}

ktl::StatusCode
KBlockFileStandard::Trim(
    /* [in] */ std::uint64_t TrimFrom,
    /* [in] */ std::uint64_t TrimToPlusOne,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ TrimContext* Async
    )

/*++

Routine Description:

    This routine will start an asynchronous Trim operation.

Arguments:

    Completion  - Supplies the completion to be called once the Trim is complete.

    ParentAsync - Supplies, optionally, the parent async to use to synchronize the completion.

    Async       - Supplies, optionally, a previously allocated async to use for this Trim request.

Return Value:

    STATUS_PENDING                  - The given completion routine will be called when the request is complete.

    STATUS_INSUFFICIENT_RESOURCES   - Insufficient memory.

--*/

{
    if (! _IsSparseFile)
    {
        return ktl::status::not_supported;
    }

    if (_IsReadOnlyFile)
    {
        return(ktl::status::access_denied);
    }
                
    TrimStandard::SPtr context;
    ktl::StatusCode status;

    if (Async) {
        context = (TrimStandard*) Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    } else {
        context = _new(KTL_TAG_FILE, GetThisAllocator()) TrimStandard(*this);
    }

    if (!context) {
        return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        return status;
    }

    context->InitializeForTrim(*this, TrimFrom, TrimToPlusOne);

    context->Start(ParentAsync, Completion);

    return ktl::status::pending;
}

#if defined(K_UseResumable)
Awaitable<ktl::StatusCode>
KBlockFileStandard::TrimAsync(
    /* [in] */ std::uint64_t TrimFrom,
    /* [in] */ std::uint64_t TrimToPlusOne,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ TrimContext* Async
    )
{
    if (!_IsSparseFile)
    {
        co_return ktl::status::not_supported;
    }

    if (_IsReadOnlyFile)
    {
        co_return ktl::status::access_denied;
    }
                
    TrimStandard::SPtr context;
    ktl::StatusCode status;

    if (Async) {
        context = (TrimStandard*)Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    }
    else {
        context = _new(KTL_TAG_FILE, GetThisAllocator()) TrimStandard(*this);
    }

    if (!context) {
        co_return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        co_return status;
    }

    context->InitializeForTrim(*this, TrimFrom, TrimToPlusOne);

    ktl::kasync::StartAwaiter::SPtr awaiter;

    status = ktl::kasync::StartAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *context,
        awaiter,
        ParentAsync,
        nullptr);

    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    status = co_await *awaiter;
    co_return status;
}

#endif

ktl::StatusCode
KBlockFileStandard::AllocateQueryAllocations(
    /* [out] */ QueryAllocationsContext::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine allocates a new QueryAllocations context.

Arguments:

    Async           - Returns the newly allocated QueryAllocations context.

    AllocationTag   - Supplies the allocation tag.

Return Value:

    NTSTATUS

--*/

{
    if (! _IsSparseFile)
    {
        return ktl::status::not_supported;
    }

    QueryAllocationsStandard* queryAllocations;
    ktl::StatusCode status;

    queryAllocations = _new(AllocationTag, GetThisAllocator()) QueryAllocationsStandard(*this);

    if (!queryAllocations) {
        return ktl::status::insufficient_resources;
    }

    status = queryAllocations->Status();

    if (!ktl::status::succeeded(status)) {
        _delete(queryAllocations);
        return status;
    }

    Async = queryAllocations;

    return ktl::status::success;
}

ktl::StatusCode
KBlockFileStandard::QueryAllocations(
    /* [in] */ std::uint64_t QueryFrom,
    /* [in] */ std::uint64_t Length,
    /* [in][out] */ std::vector<AllocatedRange>& Results,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ QueryAllocationsContext* Async
    )

/*++

Routine Description:

    This routine will start an asynchronous QueryAllocations operation.

Arguments:

    Completion  - Supplies the completion to be called once the QueryAllocations is complete.

    ParentAsync - Supplies, optionally, the parent async to use to synchronize the completion.

    Async       - Supplies, optionally, a previously allocated async to use for this QueryAllocations request.

Return Value:

    STATUS_PENDING                  - The given completion routine will be called when the request is complete.

    STATUS_INSUFFICIENT_RESOURCES   - Insufficient memory.

--*/

{
    if (! _IsSparseFile)
    {
        return ktl::status::not_supported;
    }

    QueryAllocationsStandard* context;
    ktl::StatusCode status;

    if (Async) {
        context = (QueryAllocationsStandard*) Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    } else {
        context = _new(KTL_TAG_FILE, GetThisAllocator()) QueryAllocationsStandard(*this);
    }

    if (!context) {
        return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        if (context != Async) {
            _delete(context);
        }
        return status;
    }

    context->InitializeForQueryAllocations(*this, QueryFrom, Length, Results);

    context->Start(ParentAsync, Completion);

    return ktl::status::pending;
}

#if defined(K_UseResumable)
Awaitable<ktl::StatusCode>
KBlockFileStandard::QueryAllocationsAsync(
    /* [in] */ std::uint64_t QueryFrom,
    /* [in] */ std::uint64_t Length,
    /* [in][out] */ std::vector<AllocatedRange>& Results,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL,
    /* [in][optional] */ QueryAllocationsContext* Async = NULL
    )
{
    if (!_IsSparseFile)
    {
        co_return ktl::status::not_supported;
    }

    QueryAllocationsStandard::SPtr context;
    ktl::StatusCode status;

    if (Async) {
        context = (QueryAllocationsStandard*)Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    }
    else {
        context = _new(KTL_TAG_FILE, GetThisAllocator()) QueryAllocationsStandard(*this);
    }

    if (!context) {
        co_return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        co_return status;
    }

    context->InitializeForQueryAllocations(*this, QueryFrom, Length, Results);

    ktl::kasync::StartAwaiter::SPtr awaiter;

    status = ktl::kasync::StartAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *context,
        awaiter,
        ParentAsync,
        nullptr);

    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    status = co_await *awaiter;
    co_return status;
}
#endif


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

        KInvariant(transfer->_InQueue);
        transfer->_InQueue = false;
        KInvariant(!transfer->_RefCount);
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

void
KBlockFileStandard::Zero(
    )
{
    _IsWriteThrough = false;
    _FileSize = 0;
    _PageSize = 0;
    _NumForegroundIoPacketsOutstanding = 0;
    _NumBackgroundIoPacketsOutstanding = 0;
    _MaxBackground = 2;
}

void
KBlockFileStandard::Cleanup()
{
    Close();
    while (auto packet = _FreePackets)
    {
        _FreePackets = packet->Next;
        _delete(packet);
    }
}

ktl::StatusCode
KBlockFileStandard::Initialize(
    /* [in] */ CreateDisposition Disposition,
    /* [in] */ CreateOptions Options,
    /* [in] */ bool IsWriteThrough,
    /* [in] */ bool CreateSparseFile,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine initializes a KBlockFile object.

Arguments:

    IsWriteThrough  - Supplies whether or not the file is to be opened as write through.

Return Value:

    None.

--*/

{
    ktl::StatusCode status;

    if ((_QueueDepth == 0) || (_QueueDepth > KBlockFile::DefaultQueueDepth))
    {
        status = ktl::status::invalid_parameter;
        KTraceFailedAsyncRequest(status, NULL, (std::uint64_t)this, 0);
        return status;
    }

    status = KInstrumentedComponent::Create(_InstrumentedComponent, GetThisAllocator(), GetThisAllocationTag());
    if (!ktl::status::succeeded(status)) {
        KTraceFailedAsyncRequest(status, NULL, (std::uint64_t)this, 0);
        return status;
    }
        
    //
    // IoPriorityHint defaults to not defined
    //
    _IoPriorityHint = eNotDefined;

    _IsWriteThrough = IsWriteThrough;
    _IsSparseFile = CreateSparseFile;
    _IsReadOnlyFile = (Options & eReadOnly) != 0;
    _PageSize = opensf::os::page_size();
    status = _Backend.Open(_FileName, Disposition, Options, IsWriteThrough, _FileSize);
    if (!ktl::status::succeeded(status)) { return status; }

    for (std::uint32_t i = 0; i < _QueueDepth; ++i)
    {
        auto packet = _new(AllocationTag, GetThisAllocator()) IoPacket{};
        if (!packet) { return ktl::status::insufficient_resources; }
        packet->File = this;
        packet->Next = _FreePackets;
        _FreePackets = packet;
    }

    _InstrumentedComponent->SetComponentName(_FileName);
    _InstrumentedComponent->SetReportFrequency(DefaultReportFrequency);
    return ktl::status::success;
}

void
KBlockFileStandard::DispatchIoPackets(std::unique_lock<std::mutex> lock, IoPacket* completed, ktl::StatusCode status)
{
    KNodeList<TransferStandard> ready(_Foreground.Queue.GetLinkOffset());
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
                ready.AppendTail(transfer);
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
        KAssert(completedTransfer);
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
    KInvariant(Current && Current->_InQueue && !Current->_RefCount);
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
        KInvariant(NextElement);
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
    return _Backend.Submit(packet->Type, packet->Offset,
        {packet->Buffers, packet->NumBuffers}, packet, CompleteIoPacket);
}


void
KBlockFileStandard::CompleteIoPacket(void* context, ktl::StatusCode status)
{
    auto packet = static_cast<IoPacket*>(context);
    // Another packet can finish the last owning transfer while dispatch drops the lock.
    KBlockFileStandard::SPtr file(packet->File);
    if (ktl::status::succeeded(status) && packet->IsCopy && packet->Type == eRead)
    {
        packet->Type = eWrite;
        packet->Offset = packet->TargetOffset;
        status = file->SendIoPacket(packet);
        if (status == ktl::status::pending) { return; }
    }
    file->DispatchIoPackets(std::unique_lock(file->_QueueLock), packet, status);
}

void
KBlockFileStandard::RetireIoPacket(IoPacket* packet, ktl::StatusCode status, KNodeList<TransferStandard>& ready)
{
    KInvariant(packet->NumTransferPackets <= MaxBlocksPerIo);
    for (auto transfer : std::span(packet->TransferPackets, packet->NumTransferPackets))
    {
        if (!ktl::status::succeeded(status)) { transfer->_Status = status; }
        KInvariant(transfer->_RefCount);
        if (!--transfer->_RefCount) { ready.AppendTail(transfer); }
    }

    auto& outstanding = packet->Priority == eForeground
        ? _NumForegroundIoPacketsOutstanding : _NumBackgroundIoPacketsOutstanding;
    KInvariant(outstanding);
    --outstanding;
    packet->Next = _FreePackets;
    _FreePackets = packet;
}












KBlockFileStandard::CreateContext::~CreateContext(
    )
{
    Cleanup();
}

KBlockFileStandard::CreateContext::CreateContext(
    /* [in] */ std::wstring_view FileName,
    /* [in] */ bool IsWriteThrough,
    /* [in] */ bool CreateSparseFile,
    /* [in] */ CreateDisposition Disposition,
    /* [in] */ CreateOptions Options,
    /* [in] */ std::uint32_t QueueDepth,
    /* [out] */ KBlockFile::SPtr& File,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    Zero();
    SetConstructorStatus(Initialize(FileName, IsWriteThrough, CreateSparseFile, Disposition, Options, QueueDepth, File, AllocationTag));
}

void
KBlockFileStandard::CreateContext::Zero(
    )
{
    _IsWriteThrough = false;
    _CreateSparseFile = false;
    _Disposition = eCreateNew;
    _Options = static_cast<CreateOptions>(0);
    _AllocationTag = 0;
    _QueueDepth = KBlockFile::DefaultQueueDepth;
    _File = NULL;
}

void
KBlockFileStandard::CreateContext::Cleanup(
    )
{
}

ktl::StatusCode
KBlockFileStandard::CreateContext::Initialize(
    /* [in] */ std::wstring_view FileName,
    /* [in] */ bool IsWriteThrough,
    /* [in] */ bool CreateSparseFile,
    /* [in] */ CreateDisposition Disposition,
    /* [in] */ CreateOptions Options,
    /* [in] */ std::uint32_t QueueDepth,
    /* [out] */ KBlockFile::SPtr& File,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    try { _FileName.assign(FileName); }
    catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
    _IsWriteThrough = IsWriteThrough;
    _CreateSparseFile = CreateSparseFile;
    _Disposition = Disposition;
    _Options = Options;
    _AllocationTag = AllocationTag;
    _QueueDepth = QueueDepth;
    _File = &File;

    return ktl::status::success;
}

void
KBlockFileStandard::CreateContext::OnStart(
    )
{
    //
    // Get off of the no-block worker thread pool.
    //

    GetThisKtlSystem().DefaultSystemThreadPool().QueueWorkItem(*this);
}

void
KBlockFileStandard::CreateContext::Execute(
    )
{
    auto file = _new(_AllocationTag, GetThisAllocator()) KBlockFileStandard(
        std::move(_FileName), _Disposition, _Options, _IsWriteThrough, _CreateSparseFile, _QueueDepth, _AllocationTag);
    auto const status = file ? file->Status() : ktl::status::insufficient_resources;
    if (ktl::status::succeeded(status)) { *_File = file; }
    else if (file) { _delete(file); }
    Complete(status);
}

KBlockFileStandard::SetFileSizeContext::~SetFileSizeContext(
    )
{
    Cleanup();
}

KBlockFileStandard::SetFileSizeContext::SetFileSizeContext(
    /* [in][out] */ KBlockFileStandard& File,
    /* [in] */ std::uint64_t FileSize
    )
{
    Zero();
    SetConstructorStatus(Initialize(File, FileSize));
}

void
KBlockFileStandard::SetFileSizeContext::Zero(
    )
{
    _FileSize = 0;
}

void
KBlockFileStandard::SetFileSizeContext::Cleanup(
    )
{
}

ktl::StatusCode
KBlockFileStandard::SetFileSizeContext::Initialize(
    /* [in][out] */ KBlockFileStandard& File,
    /* [in] */ std::uint64_t FileSize
    )
{
    _File = &File;
    _FileSize = FileSize;
    return ktl::status::success;
}

void
KBlockFileStandard::SetFileSizeContext::OnStart(
    )
{
    //
    // Get off of the no-block worker thread pool.
    //

    GetThisKtlSystem().DefaultSystemThreadPool().QueueWorkItem(*this);
}

void
KBlockFileStandard::SetFileSizeContext::Execute()
{
    auto status = _File->_Backend.Resize(_File->_FileSize, _FileSize, _File->_IsSparseFile);
    if (ktl::status::succeeded(status)) { _File->_FileSize = _FileSize; }
    Complete(status);
}


KBlockFileStandard::SetSystemIoPriorityHintStandard::~SetSystemIoPriorityHintStandard(
    )
{
    Cleanup();
}

KBlockFileStandard::SetSystemIoPriorityHintStandard::SetSystemIoPriorityHintStandard(
    /* [in][out] */ KBlockFileStandard& File
    )
{
    Zero();
    SetConstructorStatus(Initialize(File));
}

void
KBlockFileStandard::SetSystemIoPriorityHintStandard::Zero(
)
{
    _IoPriorityHint = eNotDefined;
}

void
KBlockFileStandard::SetSystemIoPriorityHintStandard::Cleanup(
)
{
}

ktl::StatusCode
KBlockFileStandard::SetSystemIoPriorityHintStandard::Initialize(
    /* [in][out] */ KBlockFileStandard& File
)
{
    _File = &File;
    return ktl::status::success;
}

void
KBlockFileStandard::SetSystemIoPriorityHintStandard::OnStart(
)
{
    //
    // For user mode always get off of the no-block worker thread pool.
    //
    GetThisKtlSystem().DefaultSystemThreadPool().QueueWorkItem(*this);
}

void
KBlockFileStandard::SetSystemIoPriorityHintStandard::Execute()
{
    Complete(ktl::status::not_supported);
}


KBlockFileStandard::EndOfFileStandard::~EndOfFileStandard(
    )
{
    Cleanup();
}

KBlockFileStandard::EndOfFileStandard::EndOfFileStandard(
    /* [in][out] */ KBlockFileStandard& File
    )
{
    Zero();
    SetConstructorStatus(Initialize(File));
}

void
KBlockFileStandard::EndOfFileStandard::Zero(
)
{
    _SetEndOfFile = 0;
    _GetEndOfFile = NULL;
}

void
KBlockFileStandard::EndOfFileStandard::Cleanup(
)
{
}

ktl::StatusCode
KBlockFileStandard::EndOfFileStandard::Initialize(
    /* [in][out] */ KBlockFileStandard& File
)
{
    _File = &File;
    return ktl::status::success;
}

void
KBlockFileStandard::EndOfFileStandard::OnStart(
)
{
    //
    // Always pass off of the no-block worker thread pool.
    //
    GetThisKtlSystem().DefaultSystemThreadPool().QueueWorkItem(*this);
}

void
KBlockFileStandard::EndOfFileStandard::Execute()
{
    auto status = _Operation == GetEndOfFileOperation
        ? _File->_Backend.GetEndOfFile(*_GetEndOfFile)
        : _File->_Backend.SetEndOfFile(_SetEndOfFile);
    Complete(status);
}


KBlockFileStandard::TransferStandard::~TransferStandard(
    )
{
    Cleanup();
}


KBlockFileStandard::TransferStandard::TransferStandard(
    ) 
{
    Zero();
    SetConstructorStatus(Initialize());
}

void
KBlockFileStandard::TransferStandard::InitializeForTransfer(KBlockFileStandard& file, IoPriority priority,
    TransferType type, std::uint64_t offset, void* buffer, std::uint32_t length,
    std::optional<std::uint64_t> copyTarget)
{
    _File = &file;
    _Priority = priority;
    _TransferType = type;
    _IsCopy = copyTarget.has_value();
    _InQueue = false;
    _Offset = offset;
    _TargetOffset = copyTarget.value_or(0);
    _Buffer = buffer;
    _Length = length;
    _IoBuffer = nullptr;
    _RefCount = 0;
    _Status = ktl::status::success;
    _InstrumentedOperation.SetInstrumentedComponent(*file._InstrumentedComponent);
}

void
KBlockFileStandard::TransferStandard::InitializeForTransfer(KBlockFileStandard& file, IoPriority priority,
    TransferType type, std::uint64_t offset, KIoBuffer& buffer, std::optional<std::uint64_t> copyTarget)
{
    InitializeForTransfer(file, priority, type, offset, nullptr, buffer.QuerySize(), copyTarget);
    _IoBuffer = &buffer;
}

void
KBlockFileStandard::TransferStandard::Zero(
    )
{
    _Priority = eBackground;
    _TransferType = eRead;
    _IsCopy = false;
    _InQueue = false;
    _Offset = 0;
    _TargetOffset = 0;
    _Buffer = NULL;
    _Length = 0;
    _RefCount = 0;
    _Status = ktl::status::success;
}

void
KBlockFileStandard::TransferStandard::Cleanup(
    )
{
}

ktl::StatusCode
KBlockFileStandard::TransferStandard::Initialize(
    )
{
    return ktl::status::success;
}

void
KBlockFileStandard::TransferStandard::OnStart(
    )

/*++

Routine Description:

    This routine starts off a transfer.

Arguments:

    None.

Return Value:

    None.

--*/

{
    ktl::StatusCode status;

    _InstrumentedOperation.BeginOperation();    
    
    if (DisableDiskIo) {
        Complete(ktl::status::no_such_device);
        return;
    }

    //
    // Validate that the request is properly aligned.
    //

    status = CheckAlignment();

    if (!ktl::status::succeeded(status)) {
        KTraceFailedAsyncRequest(status, this, (std::uint64_t)_File, 0);
        Complete(status);
        return;
    }

    std::unique_lock lock(_File->_QueueLock);

    //
    // Take this request and put it at the end of the line.
    //

    if (_Priority == eBackground) {
        _File->_Background.Queue.AppendTail(this);
    } else {
        _File->_Foreground.Queue.AppendTail(this);
    }

    KInvariant(!this->_InQueue);
    this->_InQueue = true;

    _File->DispatchIoPackets(std::move(lock));
}

void
KBlockFileStandard::TransferStandard::OnCancel(
    )

/*++

Routine Description:

    Basic cancel support for transfer packets that are still in the queue.

Arguments:

    None.

Return Value:

    None.

--*/

{
    std::unique_lock lock(_File->_QueueLock);

    if (!_InQueue) {

        //
        // The request is already being processed by the file system.  Don't do anything with cancel but let the request
        // complete normally instead.
        //

        lock.unlock();

        KTraceCancelCalled(this, false, false, 0);

        return;
    }

    //
    // This transfer packet is in the queue, waiting to be processed.  Just cancel it now.
    //

    if (_Priority == eBackground) {
        _File->_Background.Queue.Remove(this);
    } else {
        _File->_Foreground.Queue.Remove(this);
    }

    KInvariant(_InQueue);
    _InQueue = false;

    lock.unlock();

    //
    // Complete this request with STATUS_CANCELLED.
    //

    KTraceCancelCalled(this, true, true, 0);

    Complete(ktl::status::cancelled);
}

void
KBlockFileStandard::TransferStandard::OnReuse(
    )

/*++

Routine Description:

    This routine will free up resources held by this transfer packet.

Arguments:

    None.

Return Value:

    None.

--*/

{
    //
    // Release references.
    //

    _File = NULL;
    _IoBuffer = NULL;
}

ktl::StatusCode
KBlockFileStandard::TransferStandard::CheckAlignment(
    )

/*++

Routine Description:

    This routine verifies that the offsets, length, and memory are all 'BlockSize' aligned.

Arguments:

    None.

Return Value:

    NTSTATUS

--*/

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
        KAssert(false);
        return K_STATUS_MISALIGNED_IO;
    }
    if (alignment % _File->_PageSize) { return ktl::status::invalid_parameter; }
    return ktl::status::success;
}

KBlockFileStandard::FlushStandard::~FlushStandard(
    )
{
    Cleanup();
}

KBlockFileStandard::FlushStandard::FlushStandard(
    /* [in] */ KBlockFileStandard& File
    )
{
    Zero();
    SetConstructorStatus(Initialize(File));
}

void
KBlockFileStandard::FlushStandard::InitializeForFlush(
    /* [in][out] */ KBlockFileStandard& File
    )
{
    _File = &File;
}

void
KBlockFileStandard::FlushStandard::Zero(
    )
{
}

void
KBlockFileStandard::FlushStandard::Cleanup(
    )
{
}

ktl::StatusCode
KBlockFileStandard::FlushStandard::Initialize(
    /* [in] */ KBlockFileStandard& File
    )
{
    ktl::StatusCode status = ktl::status::success;

    static_cast<void>(File);

    return status;
}

void
KBlockFileStandard::FlushStandard::OnStart()
{
    auto status = _File->_Backend.SubmitFlush(this, OnFlushComplete);
    if (status != ktl::status::pending) { Complete(status); }
}

void
KBlockFileStandard::FlushStandard::OnReuse(
    )
{
    _File = NULL;
}

void
KBlockFileStandard::FlushStandard::OnFlushComplete(void* context, ktl::StatusCode status)
{
    static_cast<FlushStandard*>(context)->Complete(status);
}


KBlockFileStandard::TrimStandard::~TrimStandard(
    )
{
    Cleanup();
}

KBlockFileStandard::TrimStandard::TrimStandard(
    /* [in] */ KBlockFileStandard& File
    )
{
    Zero();
    SetConstructorStatus(Initialize(File));
}

void
KBlockFileStandard::TrimStandard::InitializeForTrim(
    /* [in][out] */ KBlockFileStandard& File,
    /* [in] */ std::uint64_t TrimFrom,
    /* [in] */ std::uint64_t TrimToPlusOne
    )
{
    _File = &File;
    _TrimFrom = TrimFrom;
    _TrimToPlusOne = TrimToPlusOne;
}

void
KBlockFileStandard::TrimStandard::Zero(
    )
{
}

void
KBlockFileStandard::TrimStandard::Cleanup(
    )
{
}

ktl::StatusCode
KBlockFileStandard::TrimStandard::Initialize(
    /* [in] */ KBlockFileStandard&
    )
{
    ktl::StatusCode status = ktl::status::success;

    return status;
}

void
KBlockFileStandard::TrimStandard::OnStart(
    )

/*++

Routine Description:

    This routine starts off a Trim.

Arguments:

    None.

Return Value:

    None.

--*/

{

    //
    // The Trim is officially started.  Since this is a blocking operation, we need to queue this to a system worker thread.
    //

    GetThisKtlSystem().DefaultSystemThreadPool().QueueWorkItem(*this);
}

void
KBlockFileStandard::TrimStandard::OnReuse(
    )
{
    _File = NULL;
}

void
KBlockFileStandard::TrimStandard::Execute()
{
    Complete(_File->_Backend.Trim(_TrimFrom, _TrimToPlusOne));
}


KBlockFileStandard::QueryAllocationsStandard::~QueryAllocationsStandard(
    )
{
    Cleanup();
}

KBlockFileStandard::QueryAllocationsStandard::QueryAllocationsStandard(
    /* [in] */ KBlockFileStandard& File
    )
{
    Zero();
    SetConstructorStatus(Initialize(File));
}

void
KBlockFileStandard::QueryAllocationsStandard::InitializeForQueryAllocations(
    /* [in][out] */ KBlockFileStandard& File,
    /* [in] */ std::uint64_t QueryFrom,
    /* [in] */ std::uint64_t Length,
    /* [in][out] */ std::vector<AllocatedRange>& Results
    )
{
    _File = &File;
    _QueryFrom = QueryFrom;
    _Length = Length;
    _Results = &Results;
}

void
KBlockFileStandard::QueryAllocationsStandard::Zero(
    )
{
}

void
KBlockFileStandard::QueryAllocationsStandard::Cleanup(
    )
{
}

ktl::StatusCode
KBlockFileStandard::QueryAllocationsStandard::Initialize(
    /* [in] */ KBlockFileStandard&
    )
{
    ktl::StatusCode status = ktl::status::success;

    return status;
}

void
KBlockFileStandard::QueryAllocationsStandard::OnStart(
    )

/*++

Routine Description:

    This routine starts off a QueryAllocations.

Arguments:

    None.

Return Value:

    None.

--*/

{

    //
    // The QueryAllocations is officially started.  Since this is a blocking operation, we need to queue this to a system worker thread.
    //

    GetThisKtlSystem().DefaultSystemThreadPool().QueueWorkItem(*this);
}

void
KBlockFileStandard::QueryAllocationsStandard::OnReuse(
    )
{
    _File = NULL;
}

void
KBlockFileStandard::QueryAllocationsStandard::Execute()
{
    Complete(_File->_Backend.QueryAllocations(_QueryFrom, _Length, *_Results));
}
