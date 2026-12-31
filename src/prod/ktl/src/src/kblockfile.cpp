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

                void
                InitializeForTransfer(
                    /* [in][out] */ KBlockFileStandard& File,
                    /* [in] */ IoPriority Priority,
                    /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
                    /* [in] */ TransferType Type,
                    /* [in] */ std::uint64_t Offset,
                    /* [in][byte_count(Length)] */ void* Buffer,
                    /* [in] */ std::uint32_t Length
                    );

                void
                InitializeForTransfer(
                    /* [in][out] */ KBlockFileStandard& File,
                    /* [in] */ IoPriority Priority,
                    /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
                    /* [in] */ TransferType Type,
                    /* [in] */ std::uint64_t Offset,
                    /* [in] */ KIoBuffer& IoBuffer
                    );

                void
                InitializeForCopy(
                    /* [in][out] */ KBlockFileStandard& File,
                    /* [in] */ IoPriority Priority,
                    /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
                    /* [in] */ std::uint64_t SourceOffset,
                    /* [in] */ std::uint64_t TargetOffset,
                    /* [in][byte_count(Length)] */ void* Buffer,
                    /* [in] */ std::uint32_t Length
                    );

                void
                InitializeForCopy(
                    /* [in][out] */ KBlockFileStandard& File,
                    /* [in] */ IoPriority Priority,
                    /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
                    /* [in] */ std::uint64_t SourceOffset,
                    /* [in] */ std::uint64_t TargetOffset,
                    /* [in] */ KIoBuffer& IoBuffer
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
                KListEntry ListEntryCompletion;
                                
                KBlockFileStandard::SPtr _File;
                IoPriority _Priority;
                SystemIoPriorityHint _IoPriorityHint;
                TransferType _TransferType;
                bool _IsCopy;
                bool _InQueue;
                std::uint64_t _Offset;
                std::uint64_t _TargetOffset;
                void* _Buffer;
                std::uint32_t _Length;
                KIoBuffer::SPtr _IoBuffer;
                std::atomic<std::int32_t> _RefCount;
                std::atomic<ktl::StatusCode> _Status;

                KInstrumentedOperation _InstrumentedOperation;
        };

        class FlushStandard : public FlushContext, public KThreadPool::WorkItem {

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

                void
                Execute(
                    );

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

        //
        // KBlockFile is implemented to provide high performance IO to
        // a file. Files may be sparse or non sparse. User and kernel
        // mode accesses are implemented differently. Where possible,
        // scatter/gather IO is performed.

        //
        // Each request from the users of the KBlockFile represent their
        // data in a KIoBuffer which may contain multiple discontiguous
        // memory blocks. Each request is represented by a
        // TransferStandard object. The different memory blocks in the
        // TransferStandard may be written by different IO operations
        // and thus is refcounted. Only when all IO operations for a
        // TransferStandard have completed will the TransferStandard
        // itself be completed.

        //
        // When an IO is performed and a TransferStandard is received
        // the implementation will place it on a RequestQueue. There is
        // a foreground and a background request queue. Only when all
        // foreground requests have been completed will
        // TransferStandards be removed from the background request
        // queue.

        //
        // The implementation will process the request queues in
        // DispatchIoPackets(). This routine will loop processing the
        // different memory blocks to read/write in the
        // TransferStandard and placing them into an IoPacket in a way
        // that aggregates contiguous (on disk) IO and sets up for
        // scatter/gather IO if possible. The IoPacket describes the
        // all the buffers for the IO and the TransferStandard to which
        // they belong.
        //
        static const std::uint32_t MaxIoSize = 0x100000; // 1 MB
        static const std::uint32_t MaxBlocksPerIo = MaxIoSize / BlockSize;
        static_assert(MaxBlocksPerIo <= ktl::KxmFile::MaxFragments);

        struct IoPacket {
            ktl::IoRequest Request;
            KListEntry ListEntry;
            KBlockFileStandard* File;
            IoPriority Priority;
            TransferType Type;
            bool IsCopy;
            std::uint64_t Offset;
            std::uint64_t TargetOffset;
            std::uint32_t Length;
            std::uint32_t RemainingLength;
            void* Buffer;
            std::uint32_t NumAlignedBuffers;
            ktl::KxmFile::Fragment AlignedBuffers[MaxBlocksPerIo];
            std::uint32_t NumTransferPackets;
            
            TransferStandard* TransferPackets[MaxBlocksPerIo];
        };

        struct RequestQueue {

            RequestQueue(
                );

            bool
            IsEmpty(
                );

            KNodeList<TransferStandard> Queue;
            TransferStandard* CurrentRequest;
            std::uint32_t CurrentRequestOffset;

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

        void
        DispatchIoPackets(
            );

        bool
        FillIoPacket(
            /* [in][out] */ IoPacket* Packet
            );

        void
        AddToIoPacket(
            /* [in][out] */ IoPacket* Packet,
            /* [in] */ TransferType Type,
            /* [in] */ bool IsCopy,
            /* [in] */ std::uint64_t Offset,
            /* [in] */ std::uint64_t TargetOffset,
            /* [in] */ const void* Buffer,
            /* [in] */ std::uint32_t Length,
            /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
            /* [out] */ std::uint32_t& LengthNotAdded
            );

        void
        SendIoPacket(
            /* [in][out] */ IoPacket* Packet
            );

        static
        void
        IoCompletionRoutineUserMode(
            /* [in] */ void* File,
            /* [in][out] */ ktl::IoRequest* Request,
            /* [in] */ std::uint32_t Win32ErrorCode,
            /* [in] */ std::uint32_t BytesTransferred
            );

        friend class FlushWorkItem;

        std::mutex _SpinLock;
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
        KNodeList<IoPacket> _IoPacketList;
        std::uint32_t _NumForegroundIoPacketsOutstanding;
        std::uint32_t _NumBackgroundIoPacketsOutstanding;
        std::uint32_t _MaxBackground;
        volatile std::int32_t _NumOSIoPacketsOutstanding;
        SystemIoPriorityHint _IoPriorityHint;
        void* _RegistrationContext;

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
    ) : _IoPacketList(FIELD_OFFSET(IoPacket, ListEntry)),
        _FileName(std::move(FileName)),
        _QueueDepth(QueueDepth)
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
    Handle = _Backend.CompletionHandle();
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
    ktl::StatusCode status;

    if (! IsSparseFile)
    {
        KTraceFailedAsyncRequest(ktl::status::invalid_parameter, NULL, (std::uint64_t)this, 0);
        return(ktl::status::invalid_parameter);
    }
    
    if (_IsSparseFile)
    {
        return(ktl::status::success);
    }
    
    status = _Backend.UseFileSystem();
    if (ktl::status::succeeded(status))
    {
        _IsSparseFile = IsSparseFile;
    }
    
    return(status);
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
    /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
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

    context->InitializeForTransfer(*this, Priority, IoPriorityHint, Type, Offset, Buffer, Length);

    context->Start(ParentAsync, Completion);

    return ktl::status::pending;
}

#if defined(K_UseResumable)
Awaitable<ktl::StatusCode>
KBlockFileStandard::TransferAsync(
    /* [in] */ IoPriority Priority,
    /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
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

    context->InitializeForTransfer(*this, Priority, IoPriorityHint, Type, Offset, Buffer, Length);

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
    /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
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

    context->InitializeForTransfer(*this, Priority, IoPriorityHint, Type, Offset, IoBuffer);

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
    /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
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

    context->InitializeForTransfer(*this, Priority, IoPriorityHint, Type, Offset, IoBuffer);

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
    /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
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

    context->InitializeForCopy(*this, Priority, IoPriorityHint, SourceOffset, TargetOffset, Buffer, Length);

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
    /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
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

    context->InitializeForCopy(*this, Priority, IoPriorityHint, SourceOffset, TargetOffset, IoBuffer);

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

        _SpinLock.lock();
        transfer = _Foreground.Queue.RemoveHead();
        if (!transfer) {
            transfer = _Background.Queue.RemoveHead();
        }
        _SpinLock.unlock();

        if (!transfer) {

            //
            // Nothing left to cancel.
            //

            break;
        }

        KInvariant(transfer->_InQueue);
        transfer->_InQueue = false;
        KInvariant(!transfer->_RefCount);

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
    _NumOSIoPacketsOutstanding = 0;
    _MaxBackground = 2;
    _RegistrationContext = NULL;
}

void
KBlockFileStandard::Cleanup()
{
    Close();
    while (auto packet = _IoPacketList.RemoveHead()) { _delete(packet); }
    if (_RegistrationContext)
    {
        GetThisKtlSystem().DefaultThreadPool().UnregisterIoCompletionCallback(_RegistrationContext);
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
    status = _Backend.Open(_FileName, Disposition, Options, CreateSparseFile, IsWriteThrough, _FileSize);
    if (!ktl::status::succeeded(status)) { return status; }

    status = GetThisKtlSystem().DefaultThreadPool().RegisterIoCompletionCallback(
        _Backend.CompletionHandle(), IoCompletionRoutineUserMode, this, &_RegistrationContext);
    if (!ktl::status::succeeded(status)) { return status; }

    for (std::uint32_t i = 0; i < _QueueDepth; ++i)
    {
        auto packet = _new(AllocationTag, GetThisAllocator()) IoPacket{};
        if (!packet) { return ktl::status::insufficient_resources; }
        packet->File = this;
        _IoPacketList.AppendTail(packet);
    }

    _InstrumentedComponent->SetComponentName(_FileName);
    _InstrumentedComponent->SetReportFrequency(DefaultReportFrequency);
    return ktl::status::success;
}

void
KBlockFileStandard::DispatchIoPackets(
    )

/*++

Routine Description:

    This routine sends down as many IO packets as are free and available to send down.

Arguments:

    None.

Return Value:

    None.

--*/

{
    IoPacket* ioPacket;
    bool b;

    //
    // Engage as many IO packets as possible for the remaining IO.
    //

    while (_IoPacketList.Count()) {

        ioPacket = _IoPacketList.RemoveHead();

        b = FillIoPacket(ioPacket);

        if (!b) {

            //
            // No work remains.  Return the io packet to the pool.  We are done.
            //

            _IoPacketList.AppendTail(ioPacket);

            break;
        }

        //
        // Send down IO.
        //

        _SpinLock.unlock();

        SendIoPacket(ioPacket);

        _SpinLock.lock();
    }
}

bool
KBlockFileStandard::FillIoPacket(
    /* [in][out] */ IoPacket* Packet
    )

/*++

Routine Description:

    This routine will examine the current queue of requests and determine if there is anything to place in this IO packet.
    If the IO packet is filled then this routine return TRUE, other FALSE.

    In some cases this routine will return FALSE even if there are some requests outstanding.  This can happen for priority
    reasons.  If FALSE is returned, for any reason, this routine is re-called after every io completion to re-evaluate.

Arguments:

    Packet  - Supplies the IO packet to fill.

Return Value:

    FALSE   - The IO packet was not used.

    TRUE    - The IO packet was filled as much as possible with requests at the front of the queue.

--*/

{

    //
    // Choose foreground queue unless it is empty.  If the foreground queue is empty and there are still outstanding
    // foreground IO requests, then do nothing.
    //

    RequestQueue* queue = &_Foreground;
    Packet->Priority = eForeground;

    if (queue->IsEmpty() && !_NumForegroundIoPacketsOutstanding) {

        //
        // At this point the foreground queue is empty, meaning there are no foreground requests waiting to be sent to the disk.
        // In addition, because '_NumForegroundIoPacketsOutstanding' is 0, there are no foreground requests pending to the
        // disk either.  In this case we can consider sending background requests.
        //

        if (_NumBackgroundIoPacketsOutstanding >= _MaxBackground) {

            //
            // The maximum number of background io requests has already been achieved, so we don't consider any more to
            // send down until then next IO completion.
            //

            return false;
        }
        queue = &_Background;
        Packet->Priority = eBackground;
    }

    Packet->Type = eRead;
    Packet->IsCopy = false;
    Packet->Offset = 0;
    Packet->TargetOffset = 0;
    Packet->Length = 0;
    Packet->RemainingLength = 0;
    Packet->Buffer = NULL;

    Packet->NumAlignedBuffers = 0;
    Packet->NumTransferPackets = 0;

    if (queue->CurrentRequest) {

        //
        // Try to add what remains of the current request.
        //

        if (queue->CurrentRequest->_Buffer) {

            std::uint64_t fileOffset = queue->CurrentRequest->_Offset + queue->CurrentRequestOffset;
            std::uint64_t targetOffset = queue->CurrentRequest->_TargetOffset + queue->CurrentRequestOffset;
            void* buffer = (void*) ((std::byte*) queue->CurrentRequest->_Buffer + queue->CurrentRequestOffset);
            std::uint32_t length = queue->CurrentRequest->_Length - queue->CurrentRequestOffset;
            std::uint32_t lengthNotAdded;

            AddToIoPacket(Packet, queue->CurrentRequest->_TransferType, queue->CurrentRequest->_IsCopy, fileOffset, targetOffset,
                          buffer, length, queue->CurrentRequest->_IoPriorityHint, lengthNotAdded);

            Packet->TransferPackets[Packet->NumTransferPackets++] = queue->CurrentRequest;

            if (lengthNotAdded) {

                //
                // We are leaving this request as the 'current' so we need to add a ref count for the io packet.
                //

                ++queue->CurrentRequest->_RefCount;
                queue->CurrentRequestOffset += Packet->Length;

                KInvariant(queue->CurrentRequest->_Length > queue->CurrentRequestOffset);

                goto Finish;
            }

            //
            // Here we take the ref that was there to keep the request as 'current' and use it for the io packet.
            //

            queue->CurrentRequest = NULL;
            queue->CurrentRequestOffset = 0;

        } else {

            KIoBuffer* ioBuffer = queue->CurrentRequest->_IoBuffer.RawPtr();
            KIoBufferElement* element;
            std::uint32_t offset = 0;

            for (element = ioBuffer->First(); element; element = ioBuffer->Next(*element)) {

                std::uint32_t next = offset + element->QuerySize();

                if (next > queue->CurrentRequestOffset) {

                    //
                    // We have found the first element that has not yet been transfered.
                    //

                    std::uint64_t fileOffset = queue->CurrentRequest->_Offset + queue->CurrentRequestOffset;
                    std::uint64_t targetOffset = queue->CurrentRequest->_TargetOffset + queue->CurrentRequestOffset;
                    void* buffer = (void*) ((std::byte*) element->GetBuffer() + (queue->CurrentRequestOffset - offset));
                    std::uint32_t length = next - queue->CurrentRequestOffset;
                    std::uint32_t lengthNotAdded;

                    AddToIoPacket(Packet, queue->CurrentRequest->_TransferType, queue->CurrentRequest->_IsCopy, fileOffset,
                                  targetOffset, buffer, length, queue->CurrentRequest->_IoPriorityHint, lengthNotAdded);

                    //
                    // Remember where we are on this current transfer packet.
                    //

                    queue->CurrentRequestOffset += (length - lengthNotAdded);

                    if (lengthNotAdded) {

                        KInvariant(queue->CurrentRequest->_Length > queue->CurrentRequestOffset);

                        //
                        // We cannot add any more to this io packet.  The transfer packet remains as 'current'.
                        // Add a new ref for the io packet.
                        //

                        Packet->TransferPackets[Packet->NumTransferPackets++] = queue->CurrentRequest;

                        ++queue->CurrentRequest->_RefCount;
                        goto Finish;
                    }
                }

                offset = next;
            }

            //
            // Add this transfer packet to the IO packet.  The ref is just borrowed from the 'current' ref.
            //

            Packet->TransferPackets[Packet->NumTransferPackets++] = queue->CurrentRequest;

            queue->CurrentRequest = NULL;
            queue->CurrentRequestOffset = 0;
        }
    }

    //
    // Now that the current request is exhausted follow up with the next one at the head of the queue.
    //

    while (queue->Queue.Count() && Packet->Length < MaxIoSize) {

        TransferStandard* transfer = queue->Queue.PeekHead();

        if (transfer->_Buffer) {

            std::uint32_t lengthNotAdded;

            AddToIoPacket(Packet, transfer->_TransferType, transfer->_IsCopy, transfer->_Offset, transfer->_TargetOffset,
                    transfer->_Buffer, transfer->_Length, transfer->_IoPriorityHint, lengthNotAdded);

            if (lengthNotAdded == transfer->_Length) {

                //
                // Nothing from this transfer packet could be added to this IO packet.  We are done filling this IO packet.
                //

                goto Finish;
            }

            //
            // We are doing something with this transfer packet so pull it off the queue.
            //

            queue->Queue.RemoveHead();

            KInvariant(transfer->_InQueue);
            transfer->_InQueue = false;

            if (lengthNotAdded) {

                //
                // Not all of the transfer packet was used up.  Set up a remembrance of what remains.  And then we are also
                // done with filling this IO packet.
                //

                queue->CurrentRequest = transfer;
                queue->CurrentRequestOffset = transfer->_Length - lengthNotAdded;

                KInvariant(queue->CurrentRequest->_Length > queue->CurrentRequestOffset);

                //
                // We take 2 references to this transfer packet.  The first one if for keeping it as 'current'.  The
                // second is because the of the IO packet that will refer to it.
                //

                Packet->TransferPackets[Packet->NumTransferPackets++] = queue->CurrentRequest;

                KInvariant(!queue->CurrentRequest->_RefCount);
                queue->CurrentRequest->_RefCount = 2;

                goto Finish;
            }

        } else {

            //
            // Iterate through the pieces of this IO buffer.
            //

            KIoBuffer* ioBuffer = transfer->_IoBuffer.RawPtr();
            KIoBufferElement* element;
            std::uint32_t offset = 0;
            bool removed = false;

            for (element = ioBuffer->First(); element; element = ioBuffer->Next(*element)) {

                std::uint64_t fileOffset = transfer->_Offset + offset;
                std::uint64_t targetOffset = transfer->_TargetOffset + offset;
                std::uint32_t elementSize = element->QuerySize();
                std::uint32_t lengthNotAdded;

                AddToIoPacket(Packet, transfer->_TransferType, transfer->_IsCopy, fileOffset, targetOffset, element->GetBuffer(),
                        elementSize, transfer->_IoPriorityHint, lengthNotAdded);

                if (lengthNotAdded == elementSize) {

                    //
                    // Nothing was added from this element.  We are done.  If we did anything with this transfer packet
                    // then remove it from the queue and remember where we were.
                    //

                    if (removed) {
                        Packet->TransferPackets[Packet->NumTransferPackets++] = transfer;
                        KInvariant(!transfer->_RefCount);
                        transfer->_RefCount = 2;
                        queue->CurrentRequest = transfer;
                        queue->CurrentRequestOffset = offset;

                        KInvariant(queue->CurrentRequest->_Length > queue->CurrentRequestOffset);
                    }

                    goto Finish;
                }

                //
                // We took something from this transfer packet.  Has it been removed from the queue yet?
                //

                if (!removed) {
                    removed = true;
                    queue->Queue.RemoveHead();
                    KInvariant(transfer->_InQueue);
                    transfer->_InQueue = false;
                }

                if (lengthNotAdded) {

                    //
                    // We didn't completely consume this element, so we are done.  Save where we are for the next packet.
                    //

                    queue->CurrentRequest = transfer;
                    queue->CurrentRequestOffset = offset + elementSize - lengthNotAdded;

                    KInvariant(queue->CurrentRequest->_Length > queue->CurrentRequestOffset);

                    //
                    // Set the ref count to 2, for 'current' and for the io packet.
                    //

                    Packet->TransferPackets[Packet->NumTransferPackets++] = transfer;

                    KInvariant(!transfer->_RefCount);
                    transfer->_RefCount = 2;

                    goto Finish;
                }

                offset += elementSize;
            }
        }

        //
        // The entire transfer packet was added to the IO packet.
        //
        Packet->TransferPackets[Packet->NumTransferPackets++] = transfer;

        KInvariant(!transfer->_RefCount);
        transfer->_RefCount = 1;
    }

Finish:

    if (! Packet->Length) {
        return false;
    }

    if (Packet->Priority == eForeground) {
        _NumForegroundIoPacketsOutstanding++;
    } else {
        _NumBackgroundIoPacketsOutstanding++;
    }

    return true;
}

void
KBlockFileStandard::AddToIoPacket(
    /* [in][out] */ IoPacket* Packet,
    /* [in] */ TransferType Type,
    /* [in] */ bool IsCopy,
    /* [in] */ std::uint64_t Offset,
    /* [in] */ std::uint64_t TargetOffset,
    /* [in] */ const void* Buffer,
    /* [in] */ std::uint32_t Length,
    /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
    /* [out] */ std::uint32_t& LengthNotAdded
    )

/*++

Routine Description:

    This routine adds the given buffer and length to this IO packet and returns the length that was not added.

Arguments:

    Packet          - Supplies the IO packet.

    Type            - Supplies whether this is a read or a write.

    IsCopy          - Supplies whether or not this is a copy.  A copy is a read and then a write.

    Offset          - Supplies the offset for the read or write.

    TargetOffset    - Supplies the target offset of the copy if 'IsCopy' is set to true.

    Buffer          - Supplies the buffer.

    Length          - Supplies the length.

    IoPriorityHint  - Supplies the Io priority hint to use for the request

    LengthNotAdded  - Returns the length not added.

Return Value:

    None.

--*/

{
    LengthNotAdded = Length;

    if (Packet->Buffer) {

        //
        // This packet is already defined in a form that it cannot be added to.
        //

        return;
    }

    //
    // Determine if the new stuff is aligned ok.
    //

    std::uintptr_t alignment = ((std::uintptr_t) Buffer)%_PageSize;

    if (alignment || Length%_PageSize || NoScatterGather) {

        //
        // This transfer is not aligned, or scatter gather is not allowed.  Only add it if the current packet is empty.
        //

        if (Packet->Length) {
            return;
        }

        Packet->Type = Type;
        Packet->IsCopy = IsCopy;
        Packet->Offset = Offset;
        Packet->TargetOffset = TargetOffset;
        Packet->Length = Length;
        if (Length > MaxIoSize) {
            Packet->Length = MaxIoSize;
        }
        Packet->Buffer = (void*) Buffer;

        LengthNotAdded = Length - Packet->Length;

        return;
    }

    //
    // Initialize fields for a not used packet.
    //

    if (!Packet->Length) {
        Packet->Type = Type;
        Packet->IsCopy = IsCopy;
        Packet->Offset = Offset;
        Packet->TargetOffset = TargetOffset;
        static_cast<void>(IoPriorityHint);
    }

    //
    // The new buffer is correctly aligned, and the current packet is correctly aligned.  Does this IO fall after the last one?
    //

    if (Packet->Offset + Packet->Length != Offset) {
        return;
    }

    //
    // Is this the same operation as the last one?
    //

    if (Packet->Type != Type) {
        return;
    }

    //
    // Are these both copies or both not copies?
    //

    if (Packet->IsCopy != IsCopy) {
        return;
    }

    //
    // If this is a copy, then does the target line up as well?
    //

    if (Packet->IsCopy && Packet->TargetOffset + Packet->Length != TargetOffset) {
        return;
    }

    //
    // The stars are aligned and so are these requests.
    //

    std::uint32_t length = Length;

    if (length > MaxIoSize - Packet->Length) {
        length = MaxIoSize - Packet->Length;
    }

    if (!length) {
        return;
    }

    LengthNotAdded = Length - length;

    Packet->AlignedBuffers[Packet->NumAlignedBuffers++] = {
        reinterpret_cast<std::uintptr_t>(Buffer), 0, length / _PageSize};

    Packet->Length += length;
}

void
KBlockFileStandard::SendIoPacket(/* [in][out] */ IoPacket* Packet)
{
    std::atomic_ref(g_BlockFileNumBytesSent).fetch_add(Packet->Length);
    auto& completion = Packet->Request;
    ktl::StatusCode status = ktl::status::invalid_parameter;
    if (Packet->Buffer && !(reinterpret_cast<std::uintptr_t>(Packet->Buffer) % _PageSize) &&
        !(Packet->Length % _PageSize))
    {
        Packet->AlignedBuffers[0] = {reinterpret_cast<std::uintptr_t>(Packet->Buffer), 0, Packet->Length / _PageSize};
        Packet->NumAlignedBuffers = 1;
    }
    if (Packet->NumAlignedBuffers && !(Packet->Offset % _PageSize))
    {
        status = _Backend.Submit(Packet->Type, Packet->Offset,
            {Packet->AlignedBuffers, Packet->NumAlignedBuffers}, completion);
    }
    if (status != ktl::status::pending)
    {
        completion.SetStatus(status);
        IoCompletionRoutineUserMode(this, &completion, 0, 0);
    }
}


void
KBlockFileStandard::IoCompletionRoutineUserMode(
    /* [in] */ void*,
    /* [in][out] */ ktl::IoRequest* Request,
    /* [in] */ std::uint32_t,
    /* [in] */ std::uint32_t
    )

/*++

Routine Description:

    This is the completion port linked completion routine for IO.

Arguments:

    File        - Supplies a pointer to the KBlockFileStandard object.

    Request     - Supplies the original request embedded in the packet.

Return Value:

    None.

--*/

{
    static_assert(std::is_standard_layout_v<IoPacket> && offsetof(IoPacket, Request) == 0);
    auto ioPacket = reinterpret_cast<IoPacket*>(Request);
    KBlockFileStandard* file = ioPacket->File;
    ktl::StatusCode status = Request->Status();

    KNodeList<TransferStandard> transferList(FIELD_OFFSET(TransferStandard, ListEntryCompletion));
    TransferStandard* transfer;
    std::int32_t r;
    std::uint32_t numTransferPackets;

    //
    // Update the common status on failure.
    //

    if (!ktl::status::succeeded(status)) {
        KTraceFailedAsyncRequest(status, NULL, (std::uint64_t)file, 0);
        KTraceFailedAsyncRequest(status, NULL, ioPacket->Offset, ioPacket->Length);

            for (std::uint32_t i = 0; i < ioPacket->NumTransferPackets; i++) {
                transfer = ioPacket->TransferPackets[i];
                transfer->_Status.store(status);
            }
    }

    //
    // If this is a copy, make sure that we did the write after the read.
    //

    if (ktl::status::succeeded(status) && ioPacket->IsCopy && ioPacket->Type == eRead) {
        ioPacket->Type = eWrite;
        ioPacket->Offset = ioPacket->TargetOffset;

        file->SendIoPacket(ioPacket);
        goto Finish;
    }

    //
    // Cache the list of transfer packets so the io packet can be
    // reused. The transfer packets need to be completed last as they
    // hold a reference on the KBlockFile which needs to stay in
    // existence until this routine finishes
    //

        numTransferPackets = ioPacket->NumTransferPackets;
        KInvariant(numTransferPackets <= MaxBlocksPerIo);

        for (std::uint32_t i = 0; i < numTransferPackets; i++)
        {
            transfer = ioPacket->TransferPackets[i];
            r = --transfer->_RefCount;
            KInvariant(r >= 0);
            if (r == 0) {
                transferList.AppendTail(transfer);
            }
        }

    //
    // See if there is more IO to do
    //
    file->_SpinLock.lock();

    if (ioPacket->Priority == eForeground) {
        KInvariant(file->_NumForegroundIoPacketsOutstanding);
        file->_NumForegroundIoPacketsOutstanding--;
    } else {
        KInvariant(file->_NumBackgroundIoPacketsOutstanding);
        file->_NumBackgroundIoPacketsOutstanding--;
    }

    //
    // Return the IO packet to the free list. This must be done before
    // completing the transfer packets
    //

    file->_IoPacketList.AppendTail(ioPacket);

    file->DispatchIoPackets();

    if (DisableDiskIo) {

        //
        // Grab whatever is on the queues and fail those.
        //

        KNodeList<TransferStandard> dumpQueue(FIELD_OFFSET(TransferStandard, ListEntry));
        TransferStandard* transfer1;

        dumpQueue.AppendTail(file->_Foreground.Queue);
        dumpQueue.AppendTail(file->_Background.Queue);

        file->_SpinLock.unlock();

        while (dumpQueue.Count()) {
            transfer1 = dumpQueue.RemoveHead();
            transfer1->Complete(ktl::status::no_such_device);
        }

    } else {
        file->_SpinLock.unlock();
    }

    //
    // Decrement the ref count on the transfer packets that are depending on this IO.
    //
    while (transferList.Count()) {
        bool b;

        transfer = transferList.RemoveHead();
        auto transferStatus = transfer->_Status.load();
        if (!ktl::status::succeeded(transferStatus)) {
            KTraceFailedAsyncRequest(transferStatus, transfer, transfer->_Offset, transfer->_Length);
            KTraceFailedAsyncRequest(transferStatus, transfer, transfer->_TargetOffset, transfer->_Length);
        }

        transfer->_InstrumentedOperation.EndOperation(static_cast<std::uint64_t>(transfer->_Length));
        b = transfer->Complete(transferStatus);
        KAssert(b);
    }

Finish:


    ;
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
    auto status = _File->_Backend.Resize(_File->_FileSize, _FileSize, _File->_IsSparseFile, GetThisAllocator());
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
KBlockFileStandard::TransferStandard::InitializeForTransfer(
    /* [in][out] */ KBlockFileStandard& File,
    /* [in] */ IoPriority Priority,
    /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
    /* [in] */ TransferType Type,
    /* [in] */ std::uint64_t Offset,
    /* [in][byte_count(Length)] */ void* Buffer,
    /* [in] */ std::uint32_t Length
    )
{
    _File = &File;
    _Priority = Priority;

    if (IoPriorityHint == KBlockFile::SystemIoPriorityHint::eNotDefined)
    {
        _IoPriorityHint = _File->_IoPriorityHint;
    } else {
        _IoPriorityHint = IoPriorityHint;
    }

    _TransferType = Type;
    _IsCopy = false;
    _InQueue = false;
    _Offset = Offset;
    _TargetOffset = 0;
    _Buffer = Buffer;
    _Length = Length;
    _IoBuffer = NULL;
    _RefCount = 0;
    _Status = ktl::status::success;

    _InstrumentedOperation.SetInstrumentedComponent(*(_File->_InstrumentedComponent));
}

void
KBlockFileStandard::TransferStandard::InitializeForTransfer(
    /* [in][out] */ KBlockFileStandard& File,
    /* [in] */ IoPriority Priority,
    /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
    /* [in] */ TransferType Type,
    /* [in] */ std::uint64_t Offset,
    /* [in] */ KIoBuffer& IoBuffer
    )
{
    _File = &File;
    _Priority = Priority;

    if (IoPriorityHint == KBlockFile::SystemIoPriorityHint::eNotDefined)
    {
        _IoPriorityHint = _File->_IoPriorityHint;
    } else {
        _IoPriorityHint = IoPriorityHint;
    }

    _TransferType = Type;
    _IsCopy = false;
    _InQueue = false;
    _Offset = Offset;
    _TargetOffset = 0;
    _Buffer = NULL;
    _Length = IoBuffer.QuerySize();
    _IoBuffer = &IoBuffer;
    _RefCount = 0;
    _Status = ktl::status::success;
    
    _InstrumentedOperation.SetInstrumentedComponent(*(_File->_InstrumentedComponent));
}

void
KBlockFileStandard::TransferStandard::InitializeForCopy(
    /* [in][out] */ KBlockFileStandard& File,
    /* [in] */ IoPriority Priority,
    /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
    /* [in] */ std::uint64_t SourceOffset,
    /* [in] */ std::uint64_t TargetOffset,
    /* [in][byte_count(Length)] */ void* Buffer,
    /* [in] */ std::uint32_t Length
    )
{
    _File = &File;
    _Priority = Priority;

    if (IoPriorityHint == KBlockFile::SystemIoPriorityHint::eNotDefined)
    {
        _IoPriorityHint = _File->_IoPriorityHint;
    } else {
        _IoPriorityHint = IoPriorityHint;
    }

    _TransferType = eRead;
    _IsCopy = true;
    _InQueue = false;
    _Offset = SourceOffset;
    _TargetOffset = TargetOffset;
    _Buffer = Buffer;
    _Length = Length;
    _IoBuffer = NULL;
    _RefCount = 0;
    _Status = ktl::status::success;
    
    _InstrumentedOperation.SetInstrumentedComponent(*(_File->_InstrumentedComponent));
}

void
KBlockFileStandard::TransferStandard::InitializeForCopy(
    /* [in][out] */ KBlockFileStandard& File,
    /* [in] */ IoPriority Priority,
    /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
    /* [in] */ std::uint64_t SourceOffset,
    /* [in] */ std::uint64_t TargetOffset,
    /* [in] */ KIoBuffer& IoBuffer
    )
{
    _File = &File;
    _Priority = Priority;

    if (IoPriorityHint == KBlockFile::SystemIoPriorityHint::eNotDefined)
    {
        _IoPriorityHint = _File->_IoPriorityHint;
    } else {
        _IoPriorityHint = IoPriorityHint;
    }

    _TransferType = eRead;
    _IsCopy = true;
    _InQueue = false;
    _Offset = SourceOffset;
    _TargetOffset = TargetOffset;
    _Buffer = NULL;
    _Length = IoBuffer.QuerySize();
    _IoBuffer = &IoBuffer;
    _RefCount = 0;
    _Status = ktl::status::success;
    
    _InstrumentedOperation.SetInstrumentedComponent(*(_File->_InstrumentedComponent));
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

    _File->_SpinLock.lock();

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

    _File->DispatchIoPackets();

    _File->_SpinLock.unlock();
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
    _File->_SpinLock.lock();

    if (!_InQueue) {

        //
        // The request is already being processed by the file system.  Don't do anything with cancel but let the request
        // complete normally instead.
        //

        _File->_SpinLock.unlock();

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

    _File->_SpinLock.unlock();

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
    std::uintptr_t memPtr;

    if (_Offset%BlockSize) {
        KAssert(false);
        return K_STATUS_MISALIGNED_IO;
    }

    if (_IsCopy && _TargetOffset%BlockSize) {
        KAssert(false);
        return K_STATUS_MISALIGNED_IO;
    }

    if (_Length%BlockSize) {
        KAssert(false);
        return K_STATUS_MISALIGNED_IO;
    }

    if (_Buffer) {
        memPtr = (std::uintptr_t) _Buffer;

        if (memPtr%BlockSize) {
            KAssert(false);
            return K_STATUS_MISALIGNED_IO;
        }

    } else {

        KIoBufferElement* elem;

        for (elem = _IoBuffer->First(); elem; elem = _IoBuffer->Next(*elem)) {

            memPtr = (std::uintptr_t) elem->GetBuffer();

            if (memPtr%BlockSize) {
                KAssert(false);
                return K_STATUS_MISALIGNED_IO;
            }

            if (elem->QuerySize()%BlockSize) {
                KAssert(false);
                return K_STATUS_MISALIGNED_IO;
            }
        }
    }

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
KBlockFileStandard::FlushStandard::OnStart(
    )

/*++

Routine Description:

    This routine starts off a flush.

Arguments:

    None.

Return Value:

    None.

--*/

{

    //
    // The flush is officially started.  Since this is a blocking operation, we need to queue this to a system worker thread.
    //

    GetThisKtlSystem().DefaultSystemThreadPool().QueueWorkItem(*this);

}

void
KBlockFileStandard::FlushStandard::OnReuse(
    )
{
    _File = NULL;
}

void
KBlockFileStandard::FlushStandard::Execute()
{
    Complete(_File->_Backend.Flush());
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




KBlockFileStandard::RequestQueue::RequestQueue(
    ) : Queue(FIELD_OFFSET(TransferStandard, ListEntry))
{
    CurrentRequest = NULL;
    CurrentRequestOffset = 0;
}

bool
KBlockFileStandard::RequestQueue::IsEmpty(
    )
{
    if (Queue.Count()) {
        return false;
    }

    if (CurrentRequest) {
        return false;
    }

    return true;
}
