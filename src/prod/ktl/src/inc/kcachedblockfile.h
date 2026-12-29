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
        const opensf::guid& FileId,
        KBlockFile& File,
        KReadCache& ReadCache,
        std::uint8_t NoCachingOnWrite,
        std::uint32_t AllocationTag
        );

    public:

        class SetFileSizeContext : public KAsyncContextBase {

            K_FORCE_SHARED(SetFileSizeContext);

            FAILABLE
            SetFileSizeContext(
                KCachedBlockFile& CachedFile,
                std::uint32_t AllocationTag
                );

            public:

            private:

                ktl::StatusCode
                Initialize(
                    KCachedBlockFile& CachedFile,
                    std::uint32_t AllocationTag
                    );

                void
                InitializeForSetFileSize(
                    KCachedBlockFile& CachedFile,
                    std::uint64_t FileSize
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
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void
                SetFileSizeCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                KCachedBlockFile& CachedFile,
                std::uint32_t AllocationTag
                );

            public:

            private:

                ktl::StatusCode
                Initialize(
                    KCachedBlockFile& CachedFile,
                    std::uint32_t AllocationTag
                    );

                void
                InitializeForRead(
                    KCachedBlockFile& CachedFile,
                    KBlockFile::IoPriority Priority,
                    std::uint64_t Offset,
                    std::uint32_t Length,
                    KIoBuffer::SPtr& IoBuffer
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
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void
                ReadCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                KCachedBlockFile& CachedFile,
                std::uint32_t AllocationTag
                );

            public:

            private:

                ktl::StatusCode
                Initialize(
                    KCachedBlockFile& CachedFile,
                    std::uint32_t AllocationTag
                    );

                void
                InitializeForReadSingle(
                    KCachedBlockFile& CachedFile,
                    KBlockFile::IoPriority Priority,
                    std::uint64_t Offset,
                    KIoBufferElement::SPtr& IoBufferElement
                    );

                void
                InitializeForWrite(
                    KCachedBlockFile& CachedFile,
                    KBlockFile::IoPriority Priority,
                    std::uint64_t Offset,
                    KIoBufferElement& IoBufferElement
                    );

                void
                InitializeForWriteIoBuffer(
                    KCachedBlockFile& CachedFile,
                    KBlockFile::IoPriority Priority,
                    std::uint64_t Offset,
                    KIoBuffer& IoBuffer
                    );

                void
                InitializeForCopy(
                    KCachedBlockFile& CachedFile,
                    KBlockFile::IoPriority Priority,
                    std::uint64_t SourceOffset,
                    std::uint64_t TargetOffset,
                    KIoBufferElement& IoBufferElement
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
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void
                SecondRangeLockCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void
                TransferCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                friend class KCachedBlockFile;

                KBlockFile::TransferContext::SPtr _LowerTransferContext;
                KRangeLock::AcquireContext::SPtr _RangeLockContext;
                KRangeLock::AcquireContext::SPtr _SecondRangeLockContext;

                std::uint8_t _IsCopy;
                std::uint8_t _IsWrite;
                std::uint8_t _WasCopy;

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
            const opensf::guid& FileId,
            KBlockFile& File,
            KReadCache& ReadCache,
            KCachedBlockFile::SPtr& CachedFile,
            KAllocator& Allocator,
            std::uint32_t AllocationTag = KTL_TAG_CACHED_BLOCK_FILE,
            std::uint8_t NoCachingOnWrite = false
            );

        const wchar_t*
        GetFileName(
            );

        std::uint64_t
        QueryFileSize(
            );

        std::uint8_t
        IsWriteThrough(
            );

        void
        QueryFileId(
            opensf::guid& FileId
            );

        ktl::StatusCode
        AllocateSetFileSize(
            SetFileSizeContext::SPtr& Async,
            std::uint32_t AllocationTag = KTL_TAG_CACHED_BLOCK_FILE
            );

        ktl::StatusCode
        SetFileSize(
            std::uint64_t FileSize,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            SetFileSizeContext* Async = NULL
            );

        ktl::StatusCode
        AllocateRead(
            ReadContext::SPtr& Async,
            std::uint32_t AllocationTag = KTL_TAG_CACHED_BLOCK_FILE
            );

        ktl::StatusCode
        Read(
            KBlockFile::IoPriority Priority,
            std::uint64_t Offset,
            std::uint32_t Length,
            KIoBuffer::SPtr& IoBuffer,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            ReadContext* Async = NULL
            );

        ktl::StatusCode
        AllocateTransfer(
            TransferContext::SPtr& Async,
            std::uint32_t AllocationTag = KTL_TAG_CACHED_BLOCK_FILE
            );

        ktl::StatusCode
        ReadSingle(
            KBlockFile::IoPriority Priority,
            std::uint64_t Offset,
            KIoBufferElement::SPtr& IoBufferElement,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            TransferContext* Async = NULL
            );

        ktl::StatusCode
        Write(
            KBlockFile::IoPriority Priority,
            std::uint64_t Offset,
            KIoBufferElement& IoBufferElement,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            TransferContext* Async = NULL
            );

        ktl::StatusCode
        Write(
            KBlockFile::IoPriority Priority,
            std::uint64_t Offset,
            KIoBuffer& IoBuffer,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            TransferContext* Async = NULL
            );

        ktl::StatusCode
        Copy(
            KBlockFile::IoPriority Priority,
            std::uint64_t SourceOffset,
            std::uint64_t TargetOffset,
            KIoBufferElement& IoBufferElement,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            TransferContext* Async = NULL
            );

        ktl::StatusCode
        AllocateFlush(
            KBlockFile::FlushContext::SPtr& Async,
            std::uint32_t AllocationTag = KTL_TAG_CACHED_BLOCK_FILE
            );

        ktl::StatusCode
        Flush(
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL,
            KBlockFile::FlushContext* Async = NULL
            );

        void
        CancelAll(
            );

        void
        Close(
            );

        void
        SetBackgroundQueueLength(
            std::uint32_t BackgroundQueueLength
            );

        void
        PurgeCache(
            std::uint64_t Offset,
            std::uint64_t Length
            );

        ktl::StatusCode
        AllocateRegisterForEviction(
            KReadCache::RegisterForEvictionContext::SPtr& Async,
            std::uint32_t AllocationTag = KTL_TAG_CACHED_BLOCK_FILE
            );

        void
        RegisterForEviction(
            KReadCache::RegisterForEvictionContext& Async,
            std::uint64_t FileOffset,
            KAsyncContextBase::CompletionCallback Completion,
            KAsyncContextBase* const ParentAsync = NULL
            );

        void
        Touch(
            KReadCache::RegisterForEvictionContext& Async
            );

    private:

        ktl::StatusCode
        Initialize(
            const opensf::guid& FileId,
            KBlockFile& File,
            KReadCache& ReadCache,
            std::uint8_t NoCachingOnWrite,
            std::uint32_t AllocationTag
            );

        opensf::guid _FileId;
        KBlockFile::SPtr _File;
        KReadCache::SPtr _ReadCache;
        KRangeLock::SPtr _RangeLock;
        std::uint8_t _NoCachingOnWrite;

};
