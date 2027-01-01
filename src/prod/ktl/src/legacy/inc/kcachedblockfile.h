/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    kcachedblockfile.h

Abstract:

    This file defines and implements the a cached block file object.

Author:

    Norbert P. Kusters (norbertk) 17-Dec-2010

Environment:

Notes:

Revision History:

--*/

class KCachedBlockFile : public KObject<KCachedBlockFile>, public KShared<KCachedBlockFile> {

    K_FORCE_SHARED(KCachedBlockFile);

    FAILABLE
    KCachedBlockFile(
        /* [in] */ const opensf::guid& FileId,
        /* [in][out] */ KBlockFile& File,
        /* [in][out] */ KReadCache& ReadCache,
        /* [in] */ bool NoCachingOnWrite,
        /* [in] */ std::uint32_t AllocationTag
        );

    public:

        class SetFileSizeContext : public KAsyncContextBase {

            K_FORCE_SHARED(SetFileSizeContext);

            FAILABLE
            SetFileSizeContext(
                /* [in] */ KCachedBlockFile& CachedFile,
                /* [in] */ std::uint32_t AllocationTag
                );

            public:

            private:

                ktl::StatusCode
                Initialize(
                    /* [in] */ KCachedBlockFile& CachedFile,
                    /* [in] */ std::uint32_t AllocationTag
                    );

                void
                InitializeForSetFileSize(
                    /* [in] */ KCachedBlockFile& CachedFile,
                    /* [in] */ std::uint64_t FileSize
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

                void
                RangeLockCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void
                SetFileSizeCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                friend class KCachedBlockFile;

                KRangeLock::AcquireContext::SPtr _RangeLockContext;

                KCachedBlockFile::SPtr _CachedFile;
                std::uint64_t _FileSize;

        };

        class ReadContext : public KAsyncContextBase {

            K_FORCE_SHARED(ReadContext);

            FAILABLE
            ReadContext(
                /* [in] */ KCachedBlockFile& CachedFile,
                /* [in] */ std::uint32_t AllocationTag
                );

            public:

            private:

                ktl::StatusCode
                Initialize(
                    /* [in] */ KCachedBlockFile& CachedFile,
                    /* [in] */ std::uint32_t AllocationTag
                    );

                void
                InitializeForRead(
                    /* [in] */ KCachedBlockFile& CachedFile,
                    /* [in] */ KBlockFile::IoPriority Priority,
                    /* [in] */ std::uint64_t Offset,
                    /* [in] */ std::uint32_t Length,
                    /* [out] */ KIoBuffer::SPtr& IoBuffer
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

                void
                RangeLockCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void
                ReadCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                friend class KCachedBlockFile;

                std::uint32_t _AllocationTag;
                KRangeLock::AcquireContext::SPtr _RangeLockContext;

                KCachedBlockFile::SPtr _CachedFile;
                KBlockFile::IoPriority _IoPriority;
                std::uint64_t _Offset;
                std::uint32_t _Length;
                KIoBuffer::SPtr* _IoBuffer;
                std::uint32_t _RefCount;
                ktl::StatusCode _Status;
                std::vector<KBlockFile::TransferContext::SPtr> _TransferContextArray;

        };

        class TransferContext : public KAsyncContextBase {

            K_FORCE_SHARED(TransferContext);

            FAILABLE
            TransferContext(
                /* [in] */ KCachedBlockFile& CachedFile,
                /* [in] */ std::uint32_t AllocationTag
                );

            public:

            private:

                ktl::StatusCode
                Initialize(
                    /* [in] */ KCachedBlockFile& CachedFile,
                    /* [in] */ std::uint32_t AllocationTag
                    );

                void
                InitializeForReadSingle(
                    /* [in][out] */ KCachedBlockFile& CachedFile,
                    /* [in] */ KBlockFile::IoPriority Priority,
                    /* [in] */ std::uint64_t Offset,
                    /* [in][out] */ KIoBufferElement::SPtr& IoBufferElement
                    );

                void
                InitializeForWrite(
                    /* [in][out] */ KCachedBlockFile& CachedFile,
                    /* [in] */ KBlockFile::IoPriority Priority,
                    /* [in] */ std::uint64_t Offset,
                    /* [in] */ KIoBufferElement& IoBufferElement
                    );

                void
                InitializeForWriteIoBuffer(
                    /* [in][out] */ KCachedBlockFile& CachedFile,
                    /* [in] */ KBlockFile::IoPriority Priority,
                    /* [in] */ std::uint64_t Offset,
                    /* [in] */ KIoBuffer& IoBuffer
                    );

                void
                InitializeForCopy(
                    /* [in][out] */ KCachedBlockFile& CachedFile,
                    /* [in] */ KBlockFile::IoPriority Priority,
                    /* [in] */ std::uint64_t SourceOffset,
                    /* [in] */ std::uint64_t TargetOffset,
                    /* [in] */ KIoBufferElement& IoBufferElement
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

                void
                RangeLockCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void
                SecondRangeLockCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void
                TransferCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                friend class KCachedBlockFile;

                KBlockFile::TransferContext::SPtr _LowerTransferContext;
                KRangeLock::AcquireContext::SPtr _RangeLockContext;
                KRangeLock::AcquireContext::SPtr _SecondRangeLockContext;

                bool _IsCopy;
                bool _IsWrite;
                bool _WasCopy;

                KCachedBlockFile::SPtr _CachedFile;
                KBlockFile::IoPriority _IoPriority;
                std::uint64_t _Offset;
                std::uint32_t _Length;
                KIoBufferElement::SPtr _IoBufferElement;
                KIoBuffer::SPtr _IoBuffer;

                KIoBufferElement::SPtr* _ReadIoBufferElement;
                std::uint64_t _TargetOffset;

        };

        static
        ktl::StatusCode
        Create(
            /* [in] */ const opensf::guid& FileId,
            /* [in][out] */ KBlockFile& File,
            /* [in][out] */ KReadCache& ReadCache,
            /* [out] */ KCachedBlockFile::SPtr& CachedFile,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_CACHED_BLOCK_FILE,
            /* [in] */ bool NoCachingOnWrite = false
            );

        const wchar_t*
        GetFileName(
            );

        std::uint64_t
        QueryFileSize(
            );

        bool
        IsWriteThrough(
            );

        void
        QueryFileId(
            /* [out] */ opensf::guid& FileId
            );

        ktl::StatusCode
        AllocateSetFileSize(
            /* [out] */ SetFileSizeContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_CACHED_BLOCK_FILE
            );

        ktl::StatusCode
        SetFileSize(
            /* [in] */ std::uint64_t FileSize,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL,
            /* [in][optional] */ SetFileSizeContext* Async = NULL
            );

        ktl::StatusCode
        AllocateRead(
            /* [out] */ ReadContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_CACHED_BLOCK_FILE
            );

        ktl::StatusCode
        Read(
            /* [in] */ KBlockFile::IoPriority Priority,
            /* [in] */ std::uint64_t Offset,
            /* [in] */ std::uint32_t Length,
            /* [out] */ KIoBuffer::SPtr& IoBuffer,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL,
            /* [in][optional] */ ReadContext* Async = NULL
            );

        ktl::StatusCode
        AllocateTransfer(
            /* [out] */ TransferContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_CACHED_BLOCK_FILE
            );

        ktl::StatusCode
        ReadSingle(
            /* [in] */ KBlockFile::IoPriority Priority,
            /* [in] */ std::uint64_t Offset,
            /* [in][out] */ KIoBufferElement::SPtr& IoBufferElement,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL,
            /* [in][optional] */ TransferContext* Async = NULL
            );

        ktl::StatusCode
        Write(
            /* [in] */ KBlockFile::IoPriority Priority,
            /* [in] */ std::uint64_t Offset,
            /* [in] */ KIoBufferElement& IoBufferElement,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL,
            /* [in][optional] */ TransferContext* Async = NULL
            );

        ktl::StatusCode
        Write(
            /* [in] */ KBlockFile::IoPriority Priority,
            /* [in] */ std::uint64_t Offset,
            /* [in] */ KIoBuffer& IoBuffer,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL,
            /* [in][optional] */ TransferContext* Async = NULL
            );

        ktl::StatusCode
        Copy(
            /* [in] */ KBlockFile::IoPriority Priority,
            /* [in] */ std::uint64_t SourceOffset,
            /* [in] */ std::uint64_t TargetOffset,
            /* [in] */ KIoBufferElement& IoBufferElement,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL,
            /* [in][optional] */ TransferContext* Async = NULL
            );

        ktl::StatusCode
        AllocateFlush(
            /* [out] */ KBlockFile::FlushContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_CACHED_BLOCK_FILE
            );

        ktl::StatusCode
        Flush(
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL,
            /* [in][optional] */ KBlockFile::FlushContext* Async = NULL
            );

        void
        CancelAll(
            );

        void
        Close(
            );

        void
        SetBackgroundQueueLength(
            /* [in] */ std::uint32_t BackgroundQueueLength
            );

        void
        PurgeCache(
            std::uint64_t Offset,
            std::uint64_t Length
            );

        ktl::StatusCode
        AllocateRegisterForEviction(
            /* [out] */ KReadCache::RegisterForEvictionContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_CACHED_BLOCK_FILE
            );

        void
        RegisterForEviction(
            /* [in][out] */ KReadCache::RegisterForEvictionContext& Async,
            /* [in] */ std::uint64_t FileOffset,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL
            );

        void
        Touch(
            /* [in] */ KReadCache::RegisterForEvictionContext& Async
            );

    private:

        ktl::StatusCode
        Initialize(
            /* [in] */ const opensf::guid& FileId,
            /* [in][out] */ KBlockFile& File,
            /* [in][out] */ KReadCache& ReadCache,
            /* [in] */ bool NoCachingOnWrite,
            /* [in] */ std::uint32_t AllocationTag
            );

        opensf::guid _FileId;
        KBlockFile::SPtr _File;
        KReadCache::SPtr _ReadCache;
        KRangeLock::SPtr _RangeLock;
        bool _NoCachingOnWrite;

};
