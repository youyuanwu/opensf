/*++

Module Name:

    kcachedblockfile.cpp

Abstract:

    This file contains the implementations of the KCachedBlockFile code.

Author:

    Norbert P. Kusters (norbertk) 9-Dec-2010

Environment:

    Kernel mode and User mode

Revision History:

--*/

#include <ktl.h>
#include <ktrace.h>

import std;


KCachedBlockFile::~KCachedBlockFile() = default;

KCachedBlockFile::KCachedBlockFile(
   /* [in] */ const opensf::guid& FileId,
    /* [in][out] */ KBlockFile& File,
    /* [in][out] */ KReadCache& ReadCache,
    /* [in] */ bool NoCachingOnWrite,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    SetConstructorStatus(Initialize(FileId, File, ReadCache, NoCachingOnWrite, AllocationTag));
}

ktl::StatusCode
KCachedBlockFile::Create(
    /* [in] */ const opensf::guid& FileId,
    /* [in][out] */ KBlockFile& File,
    /* [in][out] */ KReadCache& ReadCache,
    /* [out] */ KCachedBlockFile::SPtr& CachedFile,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ bool NoCachingOnWrite
    )

/*++

Routine Description:

    This routine creates a new cached block file object.

Arguments:

    File                - Supplies the non-cached file object.

    ReadCache           - Supplies the read cache to integrate this file cache into.

    CachedFile          - Returns the cached file.

    AllocationTag       - Supplies the allocation tag.

    Allocator           - Supplies the allocator.

    NoCachingOnWrite    - Supplies whether or not writes should be cached.

Return Value:

    STATUS_INSUFFICIENT_RESOURCES

    STATUS_SUCCESS

--*/

{
    KCachedBlockFile* cachedFile;
    ktl::StatusCode status;

    cachedFile = _new(AllocationTag, Allocator) KCachedBlockFile(FileId, File, ReadCache, NoCachingOnWrite, AllocationTag);

    if (!cachedFile) {
        return ktl::status::insufficient_resources;
    }

    status = cachedFile->Status();

    if (!ktl::status::succeeded(status)) {
        _delete(cachedFile);
        return status;
    }

    CachedFile = cachedFile;

    return ktl::status::success;
}

const wchar_t*
KCachedBlockFile::GetFileName(
    )
{
    return _File->GetFileName();
}

std::uint64_t
KCachedBlockFile::QueryFileSize(
    )
{
    return _File->QueryFileSize();
}

bool
KCachedBlockFile::IsWriteThrough(
    )
{
    return _File->IsWriteThrough();
}

void
KCachedBlockFile::QueryFileId(
    /* [out] */ opensf::guid& FileId
    )
{
    FileId = _FileId;
}

ktl::StatusCode
KCachedBlockFile::AllocateSetFileSize(
    /* [out] */ SetFileSizeContext::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine allocates a new set file size context.

Arguments:

    Async           - Returns the allocated set file size context.

    AllocationTag   - Supplies the allocation tag.

Return Value:

    STATUS_INSUFFICIENT_RESOURCES

    STATUS_SUCCESS

--*/

{
    SetFileSizeContext* context;
    ktl::StatusCode status;

    context = _new(AllocationTag, GetThisAllocator()) SetFileSizeContext(*this, AllocationTag);

    if (!context) {
        return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        _delete(context);
        return status;
    }

    Async = context;

    return ktl::status::success;
}

ktl::StatusCode
KCachedBlockFile::SetFileSize(
    /* [in] */ std::uint64_t FileSize,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ SetFileSizeContext* Async
    )

/*++

Routine Description:

    This routine sets the size of the file.  A range lock is taken in order to drain any outstanding IO to the part of the
    file that is being truncated.

Arguments:

    FileSize    - Supplies the new file size.

    Completion  - Supplies the completion routine.

    ParentAsync - Supplies, optionally, the parent async to synchronize the completion to.

    Async       - Supplies, optionally, the async to use for this request.

Return Value:

    STATUS_INSUFFICIENT_RESOURCES   - The async was not supplied and could not be allocated.

    STATUS_PENDING                  - The completion will be called.

--*/
{
    SetFileSizeContext* context;
    ktl::StatusCode status;

    if (Async) {
        context = Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    } else {
        context = _new(KTL_TAG_CACHED_BLOCK_FILE, GetThisAllocator()) SetFileSizeContext(*this, KTL_TAG_CACHED_BLOCK_FILE);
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

    context->InitializeForSetFileSize(*this, FileSize);

    context->Start(ParentAsync, Completion);

    return ktl::status::pending;
}

ktl::StatusCode
KCachedBlockFile::AllocateRead(
    /* [out] */ ReadContext::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine will allocate a read async context.

Arguments:

    Async           - Returns the read async context.

    AllocationTag   - Supplies the allocation tag.

Return Value:

    STATUS_INSUFFICIENT_RESOURCES

    STATUS_SUCCESS

--*/

{
    ReadContext* context;
    ktl::StatusCode status;

    context = _new(AllocationTag, GetThisAllocator()) ReadContext(*this, AllocationTag);

    if (!context) {
        return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        _delete(context);
        return status;
    }

    Async = context;

    return ktl::status::success;
}

ktl::StatusCode
KCachedBlockFile::Read(
    /* [in] */ KBlockFile::IoPriority Priority,
    /* [in] */ std::uint64_t Offset,
    /* [in] */ std::uint32_t Length,
    /* [out] */ KIoBuffer::SPtr& IoBuffer,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ ReadContext* Async
    )

/*++

Routine Description:

    This routine performs a cached read on the file.

Arguments:

    Priority    - The priority to issue the read, should the read miss the cache.

    Offset      - The offset of the read.

    Length      - The length of the read.

    IoBuffer    - Returns the IO buffer of the read.

    Completion  - Supplies the completion routine.

    ParentAsync - Supplies, optionally, the parent async to synchronize the completion with.

    Async       - Supplies, optionally, the async context to use for this request.

Return Value:

    STATUS_INSUFFICIENT_RESOURCES   - The async was not provided and the allocation of the async failed.

    STATUS_PENDING

--*/

{
    ReadContext* context;
    ktl::StatusCode status;

    if (Async) {
        context = Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    } else {
        context = _new(KTL_TAG_CACHED_BLOCK_FILE, GetThisAllocator()) ReadContext(*this, KTL_TAG_CACHED_BLOCK_FILE);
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

    context->InitializeForRead(*this, Priority, Offset, Length, IoBuffer);

    context->Start(ParentAsync, Completion);

    return ktl::status::pending;
}

ktl::StatusCode
KCachedBlockFile::AllocateTransfer(
    /* [out] */ TransferContext::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine allocates a new transfer context.

Arguments:

    Async           - Returns the new transfer context.

    AllocationTag   - Supplies the allocation tag.

Return Value:

    STATUS_INSUFFICIENT_RESOURCES

    STATUS_SUCCESS

--*/

{
    TransferContext* context;
    ktl::StatusCode status;

    context = _new(AllocationTag, GetThisAllocator()) TransferContext(*this, AllocationTag);

    if (!context) {
        return ktl::status::insufficient_resources;
    }

    status = context->Status();

    if (!ktl::status::succeeded(status)) {
        _delete(context);
        return status;
    }

    Async = context;

    return ktl::status::success;
}

ktl::StatusCode
KCachedBlockFile::ReadSingle(
    /* [in] */ KBlockFile::IoPriority Priority,
    /* [in] */ std::uint64_t Offset,
    /* [in][out] */ KIoBufferElement::SPtr& IoBufferElement,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ TransferContext* Async
    )

/*++

Routine Description:

    This routine performs a cached read on the file.  The result is guaranteed to be virtually contiguous, i.e. it is
    guaranteed to be a single IO buffer element.

Arguments:

    Priority        - The priority to issue the read, should the read miss the cache.

    Offset          - The offset of the read.

    IoBufferElement - Supplies the IO buffer element to read into.  If a cache hit is possible then this field will return a
                        a different IO buffer element.

    Completion      - Supplies the completion routine.

    ParentAsync     - Supplies, optionally, the parent async to synchronize the completion with.

    Async           - Supplies, optionally, the async context to use for this request.

Return Value:

    STATUS_INSUFFICIENT_RESOURCES   - The async was not provided and the allocation of the async failed.

    STATUS_PENDING

--*/

{
    TransferContext* context;
    ktl::StatusCode status;

    if (Async) {
        context = Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    } else {
        context = _new(KTL_TAG_CACHED_BLOCK_FILE, GetThisAllocator()) TransferContext(*this, KTL_TAG_CACHED_BLOCK_FILE);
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

    context->InitializeForReadSingle(*this, Priority, Offset, IoBufferElement);

    context->Start(ParentAsync, Completion);

    return ktl::status::pending;
}

ktl::StatusCode
KCachedBlockFile::Write(
    /* [in] */ KBlockFile::IoPriority Priority,
    /* [in] */ std::uint64_t Offset,
    /* [in] */ KIoBufferElement& IoBufferElement,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ TransferContext* Async
    )

/*++

Routine Description:

    This routine performs a write-through cached write on the file.

Arguments:

    Priority        - The priority to issue the read, should the read miss the cache.

    Offset          - The offset of the write.

    IoBufferElement - The IO buffer element to write.

    Completion      - Supplies the completion routine.

    ParentAsync     - Supplies, optionally, the parent async to synchronize the completion with.

    Async           - Supplies, optionally, the async context to use for this request.

Return Value:

    STATUS_INSUFFICIENT_RESOURCES   - The async was not provided and the allocation of the async failed.

    STATUS_PENDING

--*/

{
    TransferContext* context;
    ktl::StatusCode status;

    if (Async) {
        context = Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    } else {
        context = _new(KTL_TAG_CACHED_BLOCK_FILE, GetThisAllocator()) TransferContext(*this, KTL_TAG_CACHED_BLOCK_FILE);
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

    context->InitializeForWrite(*this, Priority, Offset, IoBufferElement);

    context->Start(ParentAsync, Completion);

    return ktl::status::pending;
}

ktl::StatusCode
KCachedBlockFile::Write(
    /* [in] */ KBlockFile::IoPriority Priority,
    /* [in] */ std::uint64_t Offset,
    /* [in] */ KIoBuffer& IoBuffer,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ TransferContext* Async
    )

/*++

Routine Description:

    This routine performs a write-through cached write on the file.

Arguments:

    Priority        - The priority to issue the read, should the read miss the cache.

    Offset          - The offset of the write.

    IoBufferElement - The IO buffer element to write.

    Completion      - Supplies the completion routine.

    ParentAsync     - Supplies, optionally, the parent async to synchronize the completion with.

    Async           - Supplies, optionally, the async context to use for this request.

Return Value:

    STATUS_INSUFFICIENT_RESOURCES   - The async was not provided and the allocation of the async failed.

    STATUS_PENDING

--*/

{
    TransferContext* context;
    ktl::StatusCode status;

    if (Async) {
        context = Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    } else {
        context = _new(KTL_TAG_CACHED_BLOCK_FILE, GetThisAllocator()) TransferContext(*this, KTL_TAG_CACHED_BLOCK_FILE);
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

    context->InitializeForWriteIoBuffer(*this, Priority, Offset, IoBuffer);

    context->Start(ParentAsync, Completion);

    return ktl::status::pending;
}

ktl::StatusCode
KCachedBlockFile::Copy(
    /* [in] */ KBlockFile::IoPriority Priority,
    /* [in] */ std::uint64_t SourceOffset,
    /* [in] */ std::uint64_t TargetOffset,
    /* [in] */ KIoBufferElement& IoBufferElement,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ TransferContext* Async
    )

/*++

Routine Description:

    This routine performs a cached copy on the file.

Arguments:

    Priority        - The priority to issue the read, should the read miss the cache.

    SourceOffset    - Supplies the offset to copy from.

    TargetOffset    - Supplies the offset to copy to.

    IoBufferElement - The IO buffer element to use for the copy.

    Completion      - Supplies the completion routine.

    ParentAsync     - Supplies, optionally, the parent async to synchronize the completion with.

    Async           - Supplies, optionally, the async context to use for this request.

Return Value:

    STATUS_INSUFFICIENT_RESOURCES   - The async was not provided and the allocation of the async failed.

    STATUS_PENDING

--*/

{
    std::uint32_t length;
    TransferContext* context;
    ktl::StatusCode status;

    //
    // It is a programming error to issue overlapping ranges.
    //

    length = IoBufferElement.QuerySize();

    KFatal((SourceOffset + length <= TargetOffset) || (TargetOffset + length <= SourceOffset));

    //
    // The ranges do not overlap, so continue.
    //

    if (Async) {
        context = Async;
        if (context->Status() != K_STATUS_NOT_STARTED) {
            context->Reuse();
        }
    } else {
        context = _new(KTL_TAG_CACHED_BLOCK_FILE, GetThisAllocator()) TransferContext(*this, KTL_TAG_CACHED_BLOCK_FILE);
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

    context->InitializeForCopy(*this, Priority, SourceOffset, TargetOffset, IoBufferElement);

    context->Start(ParentAsync, Completion);

    return ktl::status::pending;
}

ktl::StatusCode
KCachedBlockFile::AllocateFlush(
    /* [out] */ KBlockFile::FlushContext::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    return _File->AllocateFlush(Async, AllocationTag);
}

ktl::StatusCode
KCachedBlockFile::Flush(
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KBlockFile::FlushContext* Async
    )
{
    return _File->Flush(Completion, ParentAsync, Async);
}

void
KCachedBlockFile::CancelAll(
    )
{
    return _File->CancelAll();
}

void
KCachedBlockFile::Close(
    )
{
    _File->Close();
}

void
KCachedBlockFile::SetBackgroundQueueLength(
    /* [in] */ std::uint32_t BackgroundQueueLength
    )
{
    _File->SetBackgroundQueueLength(BackgroundQueueLength);
}

void
KCachedBlockFile::PurgeCache(
    std::uint64_t Offset,
    std::uint64_t Length
    )

/*++

Routine Description:

    This routine removes the given range from the read cache.

Arguments:

    Offset  - Supplies the file offset.

    Length  - Supplies the length.

Return Value:

    None.

--*/

{
    _ReadCache->RemoveRange(_FileId, Offset, Length);
}

ktl::StatusCode
KCachedBlockFile::AllocateRegisterForEviction(
    /* [out] */ KReadCache::RegisterForEvictionContext::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine allocates a register for eviction context.

Arguments:

    Async           - Returns the register for eviction context.

    AllocationTag   - Supplies the allocation tag.

Return Value:

    STATUS_INSUFFICIENT_RESOURCES

    STATUS_SUCCESS

--*/

{
    return _ReadCache->AllocateRegisterForEviction(Async, AllocationTag);
}

void
KCachedBlockFile::RegisterForEviction(
    /* [in][out] */ KReadCache::RegisterForEvictionContext& Async,
    /* [in] */ std::uint64_t FileOffset,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync
    )

/*++

Routine Description:

    This routine registers the given async to be completed upon the eviction of the given cache item.

Arguments:

    Async       - Supplies the register for eviction context.

    FileOffset  - Supplies the file offset of the cache item to register with.

    Completion  - Supplies the completion callback.

    ParentAsync - Supplies, optionally, the parent async to synchronize the completion with.

Return Value:

    None.

--*/

{
    _ReadCache->RegisterForEviction(Async, _FileId, FileOffset, Completion, ParentAsync);
}

void
KCachedBlockFile::Touch(
    /* [in] */ KReadCache::RegisterForEvictionContext& Async
    )

/*++

Routine Description:

    This routine will register a touch on the cache item that is currently registered for eviction.

Arguments:

    Async   - Supplies the register for eviction context.

Return Value:

    None.

--*/

{
    _ReadCache->Touch(Async);
}

ktl::StatusCode
KCachedBlockFile::Initialize(
    /* [in] */ const opensf::guid& FileId,
    /* [in][out] */ KBlockFile& File,
    /* [in][out] */ KReadCache& ReadCache,
    /* [in] */ bool NoCachingOnWrite,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    _FileId = FileId;
    _File = &File;
    _ReadCache = &ReadCache;
    _NoCachingOnWrite = NoCachingOnWrite;

    return KRangeLock::Create(_RangeLock, GetThisAllocator(), AllocationTag);
}

KCachedBlockFile::SetFileSizeContext::~SetFileSizeContext(
    )
{
    // Nothing.
}

KCachedBlockFile::SetFileSizeContext::SetFileSizeContext(
    /* [in] */ KCachedBlockFile& CachedFile,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    SetConstructorStatus(Initialize(CachedFile, AllocationTag));
}

ktl::StatusCode
KCachedBlockFile::SetFileSizeContext::Initialize(
    /* [in] */ KCachedBlockFile& CachedFile,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    ktl::StatusCode status;

    status = CachedFile._RangeLock->AllocateAcquire(_RangeLockContext, AllocationTag);

    if (!ktl::status::succeeded(status)) {
        return status;
    }

    _FileSize = 0;

    return ktl::status::success;
}

void
KCachedBlockFile::SetFileSizeContext::InitializeForSetFileSize(
    /* [in] */ KCachedBlockFile& CachedFile,
    /* [in] */ std::uint64_t FileSize
    )
{
    _CachedFile = &CachedFile;
    _FileSize = FileSize;
}

void
KCachedBlockFile::SetFileSizeContext::OnStart(
    )

/*++

Routine Description:

    This routine is called to start a set file size action.

Arguments:

    None.

Return Value:

    None.

--*/

{
    KAsyncContextBase::CompletionCallback completion(this, &SetFileSizeContext::RangeLockCompletion);

    //
    // As a first step, acquire the range beyond the new end of the file.
    //

    _CachedFile->_RangeLock->AcquireRange(*_RangeLockContext, _FileSize, UINT64_MAX - _FileSize, completion, this);
}

void
KCachedBlockFile::SetFileSizeContext::OnCancel(
    )
{
    _RangeLockContext->Cancel();
}

void
KCachedBlockFile::SetFileSizeContext::OnReuse(
    )
{
    _RangeLockContext->Reuse();
    _CachedFile = NULL;
}

void
KCachedBlockFile::SetFileSizeContext::RangeLockCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )

/*++

Routine Description:

    This routine is called when the range lock acquire is completed.

Arguments:

    ParentAsync - Supplies the parent async.

    Async       - Supplies the completing operation async.

Return Value:

    None.

--*/

{
    ktl::StatusCode status = Async.Status();
    KAsyncContextBase::CompletionCallback completion(this, &SetFileSizeContext::SetFileSizeCompletion);

    static_cast<void>(ParentAsync);

    //
    // If the range lock acquire was not successful (cancelled, in other words), just fail here.
    //

    if (!ktl::status::succeeded(status)) {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //
    // Proceed now with the set-file-size.
    //

    status = _CachedFile->_File->SetFileSize(_FileSize, completion, this);

    if (!ktl::status::succeeded(status)) {

        //
        // Release the range lock.
        //

        _CachedFile->_RangeLock->ReleaseRange(*_RangeLockContext);

        KTraceFailedAsyncRequest(status, this, 0, 0);

        Complete(status);
        return;
    }

    KFatal(status == ktl::status::pending);
}

void
KCachedBlockFile::SetFileSizeContext::SetFileSizeCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )

/*++

Routine Description:

    This routine is called when the underling block file's set file size operation completes.

Arguments:

    ParentAsync - Supplies the parent async.

    Async       - Supplies the completing operation async.

Return Value:

    None.

--*/

{
    ktl::StatusCode status = Async.Status();

    static_cast<void>(ParentAsync);

    //
    // The set-file-size action is complete.  Release the range lock.
    //

    _CachedFile->_RangeLock->ReleaseRange(*_RangeLockContext);

    //
    // Complete the status of this request as the status of the underlying set-file-size action.
    //

    if (!ktl::status::succeeded(status)) {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }

    Complete(status);
}

KCachedBlockFile::ReadContext::~ReadContext(
    )
{
    // Nothing.
}

KCachedBlockFile::ReadContext::ReadContext(
    /* [in] */ KCachedBlockFile& CachedFile,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    SetConstructorStatus(Initialize(CachedFile, AllocationTag));
}

ktl::StatusCode
KCachedBlockFile::ReadContext::Initialize(
    /* [in] */ KCachedBlockFile& CachedFile,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    ktl::StatusCode status;

    _AllocationTag = AllocationTag;

    status = CachedFile._RangeLock->AllocateAcquire(_RangeLockContext, AllocationTag);

    if (!ktl::status::succeeded(status)) {
        return status;
    }

    _IoPriority = KBlockFile::eBackground;
    _Offset = 0;
    _Length = 0;
    _IoBuffer = NULL;
    _RefCount = 0;
    _Status = ktl::status::success;

    return ktl::status::success;
}

void
KCachedBlockFile::ReadContext::InitializeForRead(
    /* [in] */ KCachedBlockFile& CachedFile,
    /* [in] */ KBlockFile::IoPriority Priority,
    /* [in] */ std::uint64_t Offset,
    /* [in] */ std::uint32_t Length,
    /* [out] */ KIoBuffer::SPtr& IoBuffer
    )
{
    _CachedFile = &CachedFile;
    _IoPriority = Priority;
    _Offset = Offset;
    _Length = Length;
    _IoBuffer = &IoBuffer;
    KFatal(!_RefCount);
    _Status = ktl::status::success;
    _TransferContextArray.clear();
}

void
KCachedBlockFile::ReadContext::OnStart(
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &ReadContext::RangeLockCompletion);

    //
    // As a first step, acquire the range.
    //

    _CachedFile->_RangeLock->AcquireRange(*_RangeLockContext, _Offset, _Length, completion, this);
}

void
KCachedBlockFile::ReadContext::OnCancel(
    )
{
    std::uint32_t i;

    _RangeLockContext->Cancel();

    for (i = 0; i < _TransferContextArray.size(); i++) {
        _TransferContextArray[i]->Cancel();
    }
}

void
KCachedBlockFile::ReadContext::OnReuse(
    )
{
    _RangeLockContext->Reuse();
    _CachedFile = NULL;
    _TransferContextArray.clear();
}

void
KCachedBlockFile::ReadContext::RangeLockCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )

/*++

Routine Description:

    This routine is called when the range lock acquire is completed.

Arguments:

    ParentAsync - Supplies the parent async.

    Async       - Supplies the completing operation async.

Return Value:

    None.

--*/

{
    ktl::StatusCode status = Async.Status();
    KAsyncContextBase::CompletionCallback completion(this, &ReadContext::ReadCompletion);
    std::uint64_t offset = _Offset;
    std::uint64_t end = offset + _Length;
    bool b;
    std::uint64_t actualOffset;
    KIoBufferElement::SPtr ioBufferElement;
    std::uint32_t remaining;
    std::uint32_t length;
    std::uint32_t delta;
    void* buffer;
    KBlockFile::TransferContext::SPtr transferContext;

    static_cast<void>(ParentAsync);

    //
    // If the range lock was not acquired, i.e. cancelled, then complete the request.
    //

    if (!ktl::status::succeeded(status)) {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //
    // Start off with an empty IO buffer.
    //

    status = KIoBuffer::CreateEmpty(*_IoBuffer, GetThisAllocator(), _AllocationTag);

    if (!ktl::status::succeeded(status)) {
        _CachedFile->_RangeLock->ReleaseRange(*_RangeLockContext);
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    _RefCount++;

    while (offset < end) {

        remaining = (std::uint32_t) (end - offset);

        //
        // Check the cache.
        //

        b = _CachedFile->_ReadCache->Query(_CachedFile->_FileId, offset, actualOffset, ioBufferElement);

        if (b) {

            //
            // This is a cache hit.
            //

            KFatal(offset >= actualOffset);

            delta = (std::uint32_t) (offset - actualOffset);
            length = remaining;

            if (length > ioBufferElement->QuerySize() - delta) {
                length = ioBufferElement->QuerySize() - delta;
            }

            status = (*_IoBuffer)->AddIoBufferElementReference(*ioBufferElement, delta, length, _AllocationTag);

            if (!ktl::status::succeeded(status)) {
                _Status = status;
                break;
            }

            offset += length;
            continue;
        }

        //
        // This is a cache miss, where does the next cache hit occur?
        //

        b = _CachedFile->_ReadCache->QueryEqualOrNext(_CachedFile->_FileId, offset, actualOffset);

        if (!b || actualOffset >= end) {
            actualOffset = end;
        }

        length = (std::uint32_t) (actualOffset - offset);

        status = KIoBufferElement::CreateNew(length, ioBufferElement, buffer, GetThisAllocator(), _AllocationTag);

        if (!ktl::status::succeeded(status)) {
            _Status = status;
            break;
        }

        (*_IoBuffer)->AddIoBufferElement(*ioBufferElement);

        status = _CachedFile->_File->AllocateTransfer(transferContext, _AllocationTag);

        if (!ktl::status::succeeded(status)) {
            _Status = status;
            break;
        }

        try { _TransferContextArray.push_back(transferContext); }
        catch (const std::bad_alloc&)
        {
            _Status = ktl::status::insufficient_resources;
            break;
        }

        _RefCount++;

        status = _CachedFile->_File->Transfer(_IoPriority, KBlockFile::eRead, offset, buffer, length, completion, this,
                transferContext.RawPtr());

        KFatal(status == ktl::status::pending);

        offset += length;
    }

    _RefCount--;

    if (!_RefCount) {
        _CachedFile->_RangeLock->ReleaseRange(*_RangeLockContext);

        if (ktl::status::succeeded(_Status)) {
            KFatal((*_IoBuffer)->QuerySize() == _Length);
        } else {
            KTraceFailedAsyncRequest(_Status, this, 0, 0);
        }

        Complete(_Status);
    }
}

void
KCachedBlockFile::ReadContext::ReadCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )

/*++

Routine Description:

    This routine is called when a read completes from the block file object.

Arguments:

    ParentAsync - Supplies the parent async.

    Async       - Supplies the completing request.

Return Value:

    None.

--*/

{
    ktl::StatusCode status = Async.Status();
    std::uint64_t offset;
    KIoBufferElement* elem;
    bool b;
    std::uint64_t actualOffset;

    static_cast<void>(ParentAsync);

    if (!ktl::status::succeeded(status)) {
        _Status = status;
    }

    _RefCount--;

    if (_RefCount) {
        return;
    }

    //
    // The request is complete.  Add whatever is not already in the cache, to the cache.
    //

    offset = _Offset;

    KIoBuffer* ioBuffer = _IoBuffer->RawPtr();

    for (elem = ioBuffer->First(); elem; elem = ioBuffer->Next(*elem)) {

        b = _CachedFile->_ReadCache->QueryEqualOrNext(_CachedFile->_FileId, offset, actualOffset);

        if (!b || actualOffset > offset) {

            //
            // This buffer element is not already in the cache, so, add it.
            //

            status = _CachedFile->_ReadCache->Add(_CachedFile->_FileId, offset, *elem);
            KAssert(ktl::status::succeeded(status));
        }

        offset += elem->QuerySize();
    }

    _CachedFile->_RangeLock->ReleaseRange(*_RangeLockContext);

    if (ktl::status::succeeded(_Status)) {
        KFatal((*_IoBuffer)->QuerySize() == _Length);
    } else {
        KTraceFailedAsyncRequest(_Status, this, 0, 0);
    }

    Complete(_Status);
}

KCachedBlockFile::TransferContext::~TransferContext(
    )
{
    // Nothing.
}

KCachedBlockFile::TransferContext::TransferContext(
    /* [in] */ KCachedBlockFile& CachedFile,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    SetConstructorStatus(Initialize(CachedFile, AllocationTag));
}

ktl::StatusCode
KCachedBlockFile::TransferContext::Initialize(
    /* [in] */ KCachedBlockFile& CachedFile,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    ktl::StatusCode status;

    status = CachedFile._File->AllocateTransfer(_LowerTransferContext, AllocationTag);

    if (!ktl::status::succeeded(status)) {
        return status;
    }

    status = KRangeLock::AllocateAcquireStatic(_RangeLockContext, GetThisAllocator(), AllocationTag);

    if (!ktl::status::succeeded(status)) {
        return status;
    }

    status = KRangeLock::AllocateAcquireStatic(_SecondRangeLockContext, GetThisAllocator(), AllocationTag);

    if (!ktl::status::succeeded(status)) {
        return status;
    }

    _IsCopy = false;
    _IsWrite = false;
    _WasCopy = false;
    _IoPriority = KBlockFile::eBackground;
    _Offset = 0;
    _Length = 0;
    _ReadIoBufferElement = NULL;
    _TargetOffset = 0;

    return ktl::status::success;
}

void
KCachedBlockFile::TransferContext::InitializeForReadSingle(
    /* [in][out] */ KCachedBlockFile& CachedFile,
    /* [in] */ KBlockFile::IoPriority Priority,
    /* [in] */ std::uint64_t Offset,
    /* [in][out] */ KIoBufferElement::SPtr& IoBufferElement
    )

/*++

Routine Description:

    This routine initializes this transfer context for a read operation.

Arguments:

    CachedFile  - Supplies the cached file object.

    Priority    - Supplies the IO priority.

    Offset      - Supplies the offset.

    Length      - Supplies the length.

    IoBuffer    - Returns the IO buffer of the read data.

Return Value:

    None.

--*/

{
    _IsCopy = false;
    _IsWrite = false;
    _WasCopy = false;
    _CachedFile = &CachedFile;
    _IoPriority = Priority;
    _Offset = Offset;
    _Length = IoBufferElement->QuerySize();
    _IoBufferElement = IoBufferElement;
    _IoBuffer = NULL;
    _ReadIoBufferElement = &IoBufferElement;
    _TargetOffset = 0;
}

void
KCachedBlockFile::TransferContext::InitializeForWrite(
    /* [in][out] */ KCachedBlockFile& CachedFile,
    /* [in] */ KBlockFile::IoPriority Priority,
    /* [in] */ std::uint64_t Offset,
    /* [in] */ KIoBufferElement& IoBufferElement
    )

/*++

Routine Description:

    This routine initializes this transfer context for a write operation.

Arguments:

    CachedFile      - Supplies the cached file object.

    Priority        - Supplies the IO priority.

    Offset          - Supplies the offset.

    IoBufferElement - Supplies the IO buffer element to write.

Return Value:

    None.

--*/

{
    _IsCopy = false;
    _IsWrite = true;
    _WasCopy = false;
    _CachedFile = &CachedFile;
    _IoPriority = Priority;
    _Offset = Offset;
    _Length = IoBufferElement.QuerySize();
    _IoBufferElement = &IoBufferElement;
    _IoBuffer = NULL;
    _ReadIoBufferElement = NULL;
    _TargetOffset = 0;
}

void
KCachedBlockFile::TransferContext::InitializeForWriteIoBuffer(
    /* [in][out] */ KCachedBlockFile& CachedFile,
    /* [in] */ KBlockFile::IoPriority Priority,
    /* [in] */ std::uint64_t Offset,
    /* [in] */ KIoBuffer& IoBuffer
    )
{
    _IsCopy = false;
    _IsWrite = true;
    _WasCopy = false;
    _CachedFile = &CachedFile;
    _IoPriority = Priority;
    _Offset = Offset;
    _Length = IoBuffer.QuerySize();
    _IoBufferElement = NULL;
    _IoBuffer = &IoBuffer;
    _ReadIoBufferElement = NULL;
    _TargetOffset = 0;
}

void
KCachedBlockFile::TransferContext::InitializeForCopy(
    /* [in][out] */ KCachedBlockFile& CachedFile,
    /* [in] */ KBlockFile::IoPriority Priority,
    /* [in] */ std::uint64_t SourceOffset,
    /* [in] */ std::uint64_t TargetOffset,
    /* [in] */ KIoBufferElement& IoBufferElement
    )

/*++

Routine Description:

    This routine initializes this transfer context for a copy operation.

Arguments:

    CachedFile      - Supplies the cached file object.

    Priority        - Supplies the IO priority.

    SourceOffset    - Supplies the source offset.

    TargetOffset    - Supplies the target offset.

    IoBufferElement - Supplies the IO buffer element to use for the copy.

Return Value:

    None.

--*/

{
    _IsCopy = true;
    _IsWrite = false;
    _WasCopy = true;
    _CachedFile = &CachedFile;
    _IoPriority = Priority;
    _Offset = SourceOffset;
    _Length = IoBufferElement.QuerySize();
    _IoBufferElement = &IoBufferElement;
    _IoBuffer = NULL;
    _ReadIoBufferElement = NULL;
    _TargetOffset = TargetOffset;
}

void
KCachedBlockFile::TransferContext::OnStart(
    )

/*++

Routine Description:

    This routine is the start routine for the transfer, either read-single, write, or copy.

Arguments:

    None.

Return Value:

    None.

--*/

{
    KAsyncContextBase::CompletionCallback completion(this, &TransferContext::RangeLockCompletion);
    std::uint64_t offset = _Offset;

    //
    // As a first step, acquire the range.  In the case of a copy, acquire the leftmost range first to avoid a deadlock.
    //

    if (_WasCopy && _TargetOffset < _Offset) {
        offset = _TargetOffset;
    }

    _CachedFile->_RangeLock->AcquireRange(*_RangeLockContext, offset, _Length, completion, this);
}

void
KCachedBlockFile::TransferContext::OnCancel(
    )
{
    _LowerTransferContext->Cancel();
    _RangeLockContext->Cancel();
    _SecondRangeLockContext->Cancel();
}

void
KCachedBlockFile::TransferContext::OnReuse(
    )
{
    _LowerTransferContext->Reuse();
    _RangeLockContext->Reuse();
    _SecondRangeLockContext->Reuse();
    _CachedFile = NULL;
    _IoBufferElement = NULL;
    _IoBuffer = NULL;
}

void
KCachedBlockFile::TransferContext::RangeLockCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )

/*++

Routine Description:

    This routine is called when the range lock acquire is completed.

Arguments:

    ParentAsync - Supplies the parent async.

    Async       - Supplies the completing operation async.

Return Value:

    None.

--*/

{
    ktl::StatusCode status = Async.Status();
    KAsyncContextBase::CompletionCallback completion(this, &TransferContext::SecondRangeLockCompletion);
    std::uint64_t offset;

    static_cast<void>(ParentAsync);

    //
    // If this lock acquire failed, i.e. was cancelled, then just complete the request.
    //

    if (!ktl::status::succeeded(status)) {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //
    // If this is a copy then acquire the other range.
    //

    if (_WasCopy) {

        offset = _Offset;

        if (offset < _TargetOffset) {
            offset = _TargetOffset;
        }

        _CachedFile->_RangeLock->AcquireRange(*_SecondRangeLockContext, offset, _Length, completion, this);

        return;
    }

    //
    // This is a not a copy, just invoke the remaining logic directly.
    //

    SecondRangeLockCompletion(ParentAsync, Async);
}

void
KCachedBlockFile::TransferContext::SecondRangeLockCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )

/*++

Routine Description:

    This routine is called when the second range lock acquire is completed.

Arguments:

    ParentAsync - Supplies the parent async.

    Async       - Supplies the completing operation async.

Return Value:

    None.

--*/

{
    ktl::StatusCode status = Async.Status();
    KAsyncContextBase::CompletionCallback completion(this, &TransferContext::TransferCompletion);
    bool b;
    std::uint64_t fileOffset;
    KIoBufferElement::SPtr ioBufferElement;
    KIoBufferElement::SPtr ioBufferElementReference;
    std::uint32_t length;
    std::uint32_t delta;

    static_cast<void>(ParentAsync);

    //
    // If this range lock failed, i.e. was cancelled, then complete the request.
    //

    if (!ktl::status::succeeded(status)) {
        _CachedFile->_RangeLock->ReleaseRange(*_RangeLockContext);
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    if (_IsCopy || !_IsWrite) {

        //
        // This is a copy or a read-single.  Look into the cache and see if there is a cache hit here.
        //

        b = _CachedFile->_ReadCache->Query(_CachedFile->_FileId, _Offset, fileOffset, ioBufferElement);

        if (b) {

            //
            // Check the offset and buffer element returned to make sure that the range we want is really there.
            //

            KFatal(fileOffset <= _Offset);

            delta = (std::uint32_t) (_Offset - fileOffset);

            length = ioBufferElement->QuerySize();

            KFatal(length > delta);

            length -= delta;

            if (length < _Length) {

                //
                // We didn't get everything that we wanted.  So, just proceed with the full IO.
                //

                b = false;

            } else {

                //
                // Put together an exact IO buffer element.
                //

                if (!delta && length == _Length) {

                    //
                    // We can just take this io buffer element as is.
                    //

                    _IoBufferElement = ioBufferElement;

                } else {

                    status = KIoBufferElement::CreateReference(*ioBufferElement, delta, _Length, ioBufferElementReference,
                            GetThisAllocator(), KTL_TAG_CACHED_BLOCK_FILE);

                    if (ktl::status::succeeded(status)) {

                        //
                        // Take this new IO buffer element reference as our IO buffer.
                        //

                        _IoBufferElement = ioBufferElementReference;

                    } else {

                        //
                        // The allocation failed.  Do the buffer copy as a last resort.
                        //

                        KMemCpySafe(
                            (void*)_IoBufferElement->GetBuffer(),
                            _IoBufferElement->QuerySize(), 
                            (std::uint8_t*)ioBufferElement->GetBuffer() + delta,
                            _Length);
                    }
                }
            }

            if (b) {

                //
                // We have a good cache hit.  Complete if a read, convert to write if a copy.
                //

                if (!_IsCopy) {

                    //
                    // This is a read.  Complete it.
                    //

                    *_ReadIoBufferElement = _IoBufferElement;

                    _CachedFile->_RangeLock->ReleaseRange(*_RangeLockContext);

                    Complete(ktl::status::success);
                    return;
                }

                //
                // Convert this copy into a write.
                //

                _IsCopy = false;
                _IsWrite = true;
                _Offset = _TargetOffset;

            }
        }

        if (!b) {

            //
            // In this case, there is no cache hit.  Send down either the copy or the read.
            //

            if (_IsCopy) {
                status = _CachedFile->_File->Copy(_IoPriority, _Offset, _TargetOffset, (void*) _IoBufferElement->GetBuffer(),
                        _IoBufferElement->QuerySize(), completion, this, _LowerTransferContext.RawPtr());
            } else {
                status = _CachedFile->_File->Transfer(_IoPriority, KBlockFile::eRead, _Offset,
                        (void*) _IoBufferElement->GetBuffer(), _IoBufferElement->QuerySize(), completion, this,
                        _LowerTransferContext.RawPtr());
            }

            KFatal(status == ktl::status::pending);

            return;
        }
    }

    //
    // This is a write or a copy that converted to a write.  Send it down.
    //

    if (_IoBufferElement) {
        status = _CachedFile->_File->Transfer(_IoPriority, KBlockFile::eWrite, _Offset, (void*) _IoBufferElement->GetBuffer(),
                _IoBufferElement->QuerySize(), completion, this, _LowerTransferContext.RawPtr());
    } else {
        status = _CachedFile->_File->Transfer(_IoPriority, KBlockFile::eWrite, _Offset, *_IoBuffer, completion, this,
                _LowerTransferContext.RawPtr());
    }

    KFatal(status == ktl::status::pending);
}

void
KCachedBlockFile::TransferContext::TransferCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )

/*++

Routine Description:

    This routine is the transfer completion of a copy, read-single, or write request.

Arguments:

    ParentAsync - Supplies the parent async.

    Async       - Supplies the completing request.

Return Value:

    None.

--*/

{
    ktl::StatusCode status = Async.Status();
    KIoBufferElement* ioBufferElement;
    std::uint64_t offset;

    static_cast<void>(ParentAsync);

    if (ktl::status::succeeded(status) && !_WasCopy) {

        //
        // This is a successful request, so, update the cache.
        //

        if (_IsWrite && _CachedFile->_NoCachingOnWrite) {
            _CachedFile->_ReadCache->RemoveRange(_CachedFile->_FileId, _Offset, _Length);
        } else {
            if (_IoBufferElement) {
                status = _CachedFile->_ReadCache->Add(_CachedFile->_FileId, _Offset, *_IoBufferElement);
                KAssert(ktl::status::succeeded(status));
            } else {

                offset = _Offset;

                for (ioBufferElement = _IoBuffer->First(); ioBufferElement;
                        ioBufferElement = _IoBuffer->Next(*ioBufferElement)) {

                    status = _CachedFile->_ReadCache->Add(_CachedFile->_FileId, offset, *ioBufferElement);
                    KAssert(ktl::status::succeeded(status));

                    offset += ioBufferElement->QuerySize();
                }
            }
        }
    }

    _CachedFile->_RangeLock->ReleaseRange(*_RangeLockContext);

    if (_WasCopy) {
        _CachedFile->_RangeLock->ReleaseRange(*_SecondRangeLockContext);
    }

    if (!ktl::status::succeeded(status)) {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }

    Complete(status);
}
