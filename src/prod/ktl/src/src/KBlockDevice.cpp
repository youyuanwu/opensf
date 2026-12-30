/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    KBlockDevice.cpp

Abstract:

    This file contains several implementations of the KBlockDevice abstraction.

    A block device supports block-level reads and writes.
    It is normally backed by a disk file. But it can also be backed by RAM.
    From the user's perspective, it issues I/Os against a block-addressable device
    with a linear address space.

Author:

    Peng Li (pengli)    24-Jan-2011

Environment:

    Kernel mode and User mode

Notes:

--*/

#include <limits>
#include "ktl.h"
#include "ktrace.h"

//
// A block device implemented on top of a KBlockFile object.
//


class KDiskBlockDevice : public KBlockDevice
{
    K_FORCE_SHARED(KDiskBlockDevice);

public:
    FAILABLE
    KDiskBlockDevice(
        /* [in] */ const KGuid& DeviceId,
        /* [in] */ std::uint64_t DeviceSize,
        /* [in] */ bool IsWriteThrough,
        /* [in] */ std::wstring_view FullyQualifiedDiskFileName,
        /* [in][optional] */ KReadCache* const ReadCache,
        /* [in] */ bool NoCachingOnWrite,
        /* [in] */ bool UseSparseFile,
        /* [in][optional] */ std::uint32_t ReadAheadSize,
        /* [in] */ KBlockFile::CreateOptions Options,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        );

    ktl::StatusCode
    Mount(
        /* [in] */ bool CreateNew,
        /* [in][optional] */ KReadCache* ReadCache,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr
        );

    void
    QueryDeviceAttributes(
        /* [out] */ DeviceAttributes& Attributes
        ) override;

    void
    QueryDeviceHandle(
        /* [out] */ void*& Handle
        ) override;

    ktl::StatusCode
    AllocateReadContext(
        /* [out] */ KAsyncContextBase::SPtr& Async,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) override;

    ktl::StatusCode
    AllocateNonContiguousReadContext(
        /* [out] */ KAsyncContextBase::SPtr& Async,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) override;

    ktl::StatusCode
    AllocateWriteContext(
        /* [out] */ KAsyncContextBase::SPtr& Async,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) override;

    ktl::StatusCode
    AllocateFlushContext(
        /* [out] */ KAsyncContextBase::SPtr& Async,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) override;

    ktl::StatusCode
    AllocateTrimContext(
        /* [out] */ KAsyncContextBase::SPtr& Async,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) override;

    ktl::StatusCode
    AllocateSetSystemIoPriorityHintContext(
        /* [out] */ KAsyncContextBase::SPtr& Async,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) override;

    ktl::StatusCode
    AllocateQueryAllocationsContext(
        /* [out] */ KAsyncContextBase::SPtr& Async,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) override;

    ktl::StatusCode
    Read(
        /* [in] */ std::uint64_t Offset,
        /* [in] */ std::uint32_t Length,
        /* [in] */ bool ContiguousIoBuffer,
        /* [out] */ KIoBuffer::SPtr& IoBuffer,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
        /* [in][optional] */ KAsyncContextBase::SPtr Async = nullptr
        ) override;

    ktl::StatusCode
    ReadNonContiguous(
        /* [in] */ std::uint64_t Offset,
        /* [in] */ std::uint32_t ReadLength,
        /* [in] */ std::uint32_t BufferLength,
        /* [out] */ KIoBuffer::SPtr& IoBuffer,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
        /* [in][optional] */ KAsyncContextBase::SPtr Async = nullptr,
        /* [in][optional] */ KArray<KAsyncContextBase::SPtr>* const BlockDeviceReadOps = nullptr
        ) override;

    ktl::StatusCode
    Write(
        /* [in] */ std::uint64_t Offset,
        /* [in] */ KIoBuffer& IoBuffer,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
        /* [in][optional] */ KAsyncContextBase::SPtr Async = nullptr
        ) override;

    ktl::StatusCode
    Write(
        /* [in] */ KBlockFile::IoPriority IoPriority,
        /* [in] */ std::uint64_t Offset,
        /* [in] */ KIoBuffer& IoBuffer,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
        /* [in][optional] */ KAsyncContextBase::SPtr Async = nullptr
        ) override;

    ktl::StatusCode
    Write(
        /* [in] */ KBlockFile::IoPriority IoPriority,
        /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
        /* [in] */ std::uint64_t Offset,
        /* [in] */ KIoBuffer& IoBuffer,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
        /* [in][optional] */ KAsyncContextBase::SPtr Async = nullptr
        ) override;

    ktl::StatusCode
    Flush(
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
        /* [in][optional] */ KAsyncContextBase::SPtr Async = nullptr
        ) override;

    ktl::StatusCode
    Trim(
        /* [in] */ std::uint64_t TrimFrom,
        /* [in] */ std::uint64_t TrimToPlusOne,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
        /* [in][optional] */ KAsyncContextBase::SPtr Async = nullptr
        ) override;

    ktl::StatusCode
    QueryAllocations(
        /* [in] */ std::uint64_t QueryFrom,
        /* [in] */ std::uint64_t Length,
        /* [in][out] */ std::vector<KBlockFile::AllocatedRange>& Results,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
        /* [in][optional] */ KAsyncContextBase::SPtr Async = nullptr
        ) override;

    ktl::StatusCode
    SetSystemIoPriorityHint(
        /* [in] */ KBlockFile::SystemIoPriorityHint Hint,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
        /* [in][optional] */ KAsyncContextBase::SPtr Async = nullptr
        ) override ;

    ktl::StatusCode
    SetSparseFile(
        /* [in] */ bool IsSparseFile
        ) override ;
    
    void
    Close(
        ) override;

private:
    class KReadAheadContextImp;
    class KReadAheadContextOp;
    class KWriteAheadContextOp;

    ktl::StatusCode CreateKReadAheadContextImp(
        /* [in] */ std::uint32_t ReadAheadSize,
        /* [out] */ KSharedPtr<KDiskBlockDevice::KReadAheadContextImp>& Context
        );

    ktl::StatusCode
    CreateKWriteAheadContextOp(
        /* [out] */ KSharedPtr<KDiskBlockDevice::KWriteAheadContextOp>& Context
    );

    ktl::StatusCode
    CreateKReadAheadContextOp(
        /* [out] */ KSharedPtr<KDiskBlockDevice::KReadAheadContextOp>& Context
    );

    __inline bool
    IsReadAheadEnabled()
    {
        return(_ReadAheadContext);
    }

    __inline bool
    IsReadAheadEligible(
        /* [in] */ std::uint64_t Offset,
        /* [in] */ std::uint32_t Length
    )
    {
        //
        // Reads are eligible when the length of the read is smaller
        // than our read ahead size and the read is done at an offset
        // where there is enough space left to read ahead the full read
        // ahead buffer
        //
        return( (Length < _ReadAheadContext->_ReadAheadSize) &&
                (Offset < (_File->QueryFileSize() - _ReadAheadContext->_ReadAheadSize)) );
    };

    class KReadAheadContextImp : public KObject<KReadAheadContextImp>, public KShared<KReadAheadContextImp>
    {
        friend KBlockDevice;
        friend KDiskBlockDevice;
        friend KReadAheadContextOp;
        friend KWriteAheadContextOp;

        K_FORCE_SHARED(KReadAheadContextImp);

        KReadAheadContextImp(
            /* [in] */ KDiskBlockDevice& BlockDevice,
            /* [in] */ std::uint32_t ReadAheadSize);

    private:
        void Invalidate(
            /* [in] */ std::uint64_t Offset
            );

        void SetReadAheadBuffer(
            /* [in][optional] */ KIoBuffer* ReadAheadBuffer,
            /* [in] */ std::uint64_t BaseOffset,
            /* [in] */ std::uint64_t TopReadAheadOffset
       );

        void UpdateReadAheadBuffer(
            /* [in] */ KIoBuffer& ReadAheadBuffer,
            /* [in] */ std::uint64_t BaseOffset,
            /* [in] */ std::uint64_t TopReadAheadOffset
       );

        ktl::StatusCode TryGetFromReadAheadBuffer(
            /* [in] */ std::uint64_t Offset,
            /* [in] */ std::uint32_t Length,
            /* [out] */ KIoBuffer::SPtr& IoBuffer
        );

        bool
        InvalidateReadAheadIfNeeded(
            /* [in] */ std::uint64_t Offset,
            /* [in] */ std::uint32_t Length
        );


        //
        // General members
        //
        std::mutex _Lock;
        KDiskBlockDevice* _BlockDevice;
        std::uint32_t _ReadAheadSize;

        std::uint64_t _BaseOffset;
        std::uint64_t _TopReadAheadOffset;
        KIoBuffer::SPtr _ReadAheadBuffer;
    };

    class KReadAheadContextOp : public KAsyncContextBase
    {

        K_FORCE_SHARED(KReadAheadContextOp);

        friend KDiskBlockDevice;

        KReadAheadContextOp(
            /* [in] */ KDiskBlockDevice& BlockDevice
            );

        void
        StartRead(
            /* [in] */ std::uint64_t Offset,
            /* [in] */ std::uint32_t Length,
            /* [out] */ KIoBuffer::SPtr& IoBuffer,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync
            );

    private:
        void ReadCompleted(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

    protected:
        void
            OnStart(
            ) override;

        void
            OnReuse(
            ) override;

        void
            OnCompleted(
            ) override;

        void
            OnCancel(
            ) override;

        //
        // General members
        //
        KDiskBlockDevice::SPtr _BlockDevice;
        KBlockFile::TransferContext::SPtr _TransferContext;

        //
        // Parameters to api
        //
        std::uint64_t _Offset;
        std::uint32_t _Length;
        KIoBuffer::SPtr* _IoBuffer;

        //
        // Members needed for functionality
        //
        KIoBuffer::SPtr _ReadAheadBufferInProgress;
    };

    class KWriteAheadContextOp : public KAsyncContextBase
    {

        K_FORCE_SHARED(KWriteAheadContextOp);

        friend KDiskBlockDevice;

        KWriteAheadContextOp(
            /* [in] */ KDiskBlockDevice& _BlockDevice
            );

        void
        StartWrite(
            /* [in] */ KBlockFile::IoPriority IoPriority,
            /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
            /* [in] */ std::uint64_t Offset,
            /* [in] */ KIoBuffer& IoBuffer,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync
            );

    private:
        void WriteCompleted(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

    protected:
        void
            OnStart(
            ) override;

        void
            OnReuse(
            ) override;

        void
            OnCompleted(
            ) override;

        void
            OnCancel(
            ) override;

        //
        // General members
        //
        KDiskBlockDevice::SPtr _BlockDevice;
        KBlockFile::TransferContext::SPtr _TransferContext;

        //
        // Parameters to api
        //
        KBlockFile::IoPriority _IoPriority;
        KBlockFile::SystemIoPriorityHint _IoPriorityHint;
        std::uint64_t _Offset;
        KIoBuffer::SPtr _IoBuffer;

        //
        // Members needed for functionality
        //
        std::uint32_t _Length;
    };

private:
    class MountContext;
    class CachedReadContext;
    class NonContiguousReadContext;

    DeviceAttributes _Attributes;
    KBlockFile::SPtr _File;
    std::wstring _FileName;
    bool _UseSparseFile;
    KBlockFile::CreateOptions _Options;

    const std::uint32_t _AllocationTag;

    KCachedBlockFile::SPtr _CachedFile;

    KReadAheadContextImp::SPtr _ReadAheadContext;
};

//
// This is the async context for the KDiskBlockDevice::Mount() API.
//

class KDiskBlockDevice::MountContext : public KAsyncContextBase
{
    K_FORCE_SHARED(MountContext);
public:
    NOFAIL
    MountContext(
        /* [in] */ KDiskBlockDevice& BlockDevice
        );

    void
    StartMount(
        /* [in] */ bool CreateNew,
        /* [in][optional] */ KReadCache* ReadCache,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr
        );

private:
    void
    OnStart();

    void
    OnReuse();

    void
    CreateFileCompletion(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase& CompletingOperation
        );

    void
    SetFileSizeCompletion(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase& CompletingOperation
        );

    void
    CauseFileDeletion(ktl::StatusCode StatusToCompleteWith);

    void
    DeleteFileCompletion(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase& CompletingOperation
        );

    KDiskBlockDevice::SPtr _BlockDevice;
    KBlockFile::SPtr _File;
    bool _CreateNew;
    ktl::StatusCode _CreationFailureStatus;

    KReadCache::SPtr _ReadCache;

};

//
// This is the async context for the KDiskBlockDevice::Read() API, whenever the KDiskBlockDevice is in cached mode.
//

class KDiskBlockDevice::CachedReadContext : public KAsyncContextBase {

    K_FORCE_SHARED(CachedReadContext);

    FAILABLE
    CachedReadContext(
        /* [in] */ KDiskBlockDevice& BlockDevice
        );

    public:

    private:

        ktl::StatusCode
        Initialize(
            /* [in] */ KDiskBlockDevice& BlockDevice
            );

        void
        InitializeForRead(
            /* [in][out] */ KDiskBlockDevice& BlockDevice,
            /* [in] */ std::uint64_t Offset,
            /* [in] */ std::uint32_t Length,
            /* [in] */ bool ContiguousIoBuffer,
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
        ContinueRoutine(
            /* [in] */ ktl::StatusCode LastStatus
            );

        void
        AsyncCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        friend class KDiskBlockDevice;

        KCachedBlockFile::ReadContext::SPtr _ReadContext;

        KDiskBlockDevice::SPtr _BlockDevice;
        std::uint64_t _Offset;
        std::uint32_t _Length;
        bool _ContiguousIoBuffer;
        KIoBuffer::SPtr* _IoBuffer;

        std::uint32_t _Phase;

};

//
// This is the async context for the KDiskBlockDevice::ReadNonContiguous() API
//
class KDiskBlockDevice::NonContiguousReadContext : public KAsyncContextBase {

    K_FORCE_SHARED(NonContiguousReadContext);

    private:

        void
        Initialize(
            );

        ktl::StatusCode
        InitializeForRead(
            /* [in][out] */ KDiskBlockDevice& BlockDevice,
            /* [in] */ std::uint64_t Offset,
            /* [in] */ std::uint32_t ReadLength,
            /* [in] */ std::uint32_t BufferLength,
            /* [in][optional] */ KArray<KAsyncContextBase::SPtr>* BlockDeviceReadOps,
            /* [out] */ KIoBuffer::SPtr& IoBuffer
            );

        void
        OnStart(
            ) override ;

        void
        OnCancel(
            ) override ;

        void
        OnReuse(
            ) override ;

        void
        OnCompleted(
            ) override ;

        void
        ContinueRoutine(
            /* [in] */ ktl::StatusCode LastStatus
            );

        enum { UninitializedForRead  = -1, Initial = 0, Reading = 1, AggregateReads = 2 } _State;

        void
        AsyncCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        friend class KDiskBlockDevice;

        KDiskBlockDevice::SPtr _BlockDevice;
        std::uint64_t _Offset;
        std::uint32_t _ReadLength;
        std::uint32_t _BufferLength;
        std::vector<KAsyncContextBase::SPtr> _BlockDeviceReadOps;
        KIoBuffer::SPtr* _IoBuffer;

        KIoBuffer::SPtr _AggregateIoBuffer;
        std::vector<KIoBuffer::SPtr> _IoBuffers;
        std::uint32_t _OutstandingReads;
        ktl::StatusCode _FinalStatus;
};


KDiskBlockDevice::KDiskBlockDevice(
    /* [in] */ const KGuid& DeviceId,
    /* [in] */ std::uint64_t DeviceSize,
    /* [in] */ bool IsWriteThrough,
    /* [in] */ std::wstring_view FullyQualifiedDiskFileName,
    /* [in][optional] */ KReadCache* const ReadCache,
    /* [in] */ bool NoCachingOnWrite,
    /* [in] */ bool UseSparseFile,
    /* [in][optional] */ std::uint32_t ReadAheadSize,
    /* [in] */ KBlockFile::CreateOptions Options,
    /* [in] */ std::uint32_t AllocationTag
    ) :
    _AllocationTag(AllocationTag)

/*++

Routine Description:

    This routine is the ctor of KDiskBlockDevice.

Arguments:

    DeviceId - Supplies the logic ID of this block device.

    DeviceSize - Supplies the size of this device in bytes. It must be multiples of KBlockDevice::_BlockSize.

    IsWriteThrough - Indicates if writes to this device are all write-through.
        A 'TRUE' flag may be neccessary for correctness in certain scenarios, such as logging,
        but may have degraded write performance.

    FullyQualifiedDiskFileName - Supplies the fully qualified name of the file that provides storage for this device.
        For example, L"\\Device\\HarddiskVolume1\\myfile.dat" and L"\\??\\C:\\myfile.dat" are both fully qualified file names.
        See NtCreateFile() for more information of fully qualified file names.

    AllocationTag - Supplies the default tag for internal allocations.

    Allocator - Supplies the default allocator.

Return Value:

    None

--*/

{
    ktl::StatusCode status;

    KAssert(DeviceSize % KBlockDevice::_BlockSize == 0);

    KDiskBlockDevice::KReadAheadContextImp::SPtr readAheadContext = nullptr;

    if (ReadAheadSize > 0)
    {
        status = CreateKReadAheadContextImp(ReadAheadSize, readAheadContext);
        if (!ktl::status::succeeded(status))
        {
            SetConstructorStatus(status);
            return;
        }
    }

    _ReadAheadContext = readAheadContext;

    _Attributes.DeviceId = DeviceId;
    _Attributes.DeviceSize = DeviceSize;
    _Attributes.IsPersistent = true;
    _Attributes.IsWriteThrough = IsWriteThrough;
    _Attributes.IsReadCacheEnabled = ReadCache ? true : false;
    _Attributes.NoCachingOnWrite = NoCachingOnWrite;

    _UseSparseFile = UseSparseFile;
    _Options = Options;

    _File = nullptr;

    try { _FileName.assign(FullyQualifiedDiskFileName); }
    catch (const std::bad_alloc&) { SetConstructorStatus(ktl::status::insufficient_resources); }

    _CachedFile = nullptr;
}

KDiskBlockDevice::~KDiskBlockDevice()

/*++

Routine Description:

    This routine is the dtor of KDiskBlockDevice.

Arguments:

    None

Return Value:

    None

--*/

{
}

ktl::StatusCode
KDiskBlockDevice::Mount(
    /* [in] */ bool CreateNew,
    /* [in][optional] */ KReadCache* ReadCache,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync
    )

/*++

Routine Description:

    This routine 'mounts' the block device. If CreateNew is 'TRUE', it creates a file and sets the file size to the device size.
    Otherwise, it opens the existing file and sets the file size.

Arguments:

    CreateNew - Indicates if we want to create a new device, or open an existing one.

    ReadCache - Supplies, optionally, a read cache to use for caching file data.

    Completion - Supplies the async completion callback delegate.

    ParentAsync - Supplies an optional parent async context.

Return Value:

    Appropriate error code or STATUS_PENDING.

--*/

{
    MountContext::SPtr async = _new(_AllocationTag, GetThisAllocator()) KDiskBlockDevice::MountContext(*this);
    if (!async)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode status = async->Status();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    async->StartMount(CreateNew, ReadCache, Completion, ParentAsync);
    return ktl::status::pending;
}

//
// Implementation of KDiskBlockDevice::MountContext
//

KDiskBlockDevice::MountContext::MountContext(
    /* [in] */ KDiskBlockDevice& BlockDevice
    ) :
    _BlockDevice(&BlockDevice),
    _File(nullptr)

/*++

Routine Description:

    This routine is the ctor of MountContext.

Arguments:

    BlockDevice - Supplies the block device object.

Return Value:

    None

--*/

{
}

KDiskBlockDevice::MountContext::~MountContext()

/*++

Routine Description:

    This routine is the dtor of MountContext.

Arguments:

    None

Return Value:

    None

--*/

{
}

void
KDiskBlockDevice::MountContext::OnReuse()

/*++

Routine Description:

    This routine is invoked when Reuse() is called on this object.

Arguments:

    None

Return Value:

    None

--*/

{
    _BlockDevice = nullptr;
    _File = nullptr;
    _ReadCache = nullptr;
}

void
KDiskBlockDevice::MountContext::StartMount(
    /* [in] */ bool CreateNew,
    /* [in][optional] */ KReadCache* ReadCache,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync
    )

/*++

Routine Description:

    This routine starts mounting the block device.

Arguments:

    CreateNew - Indicates if we want to create a new device, or open an existing one.

    ReadCache - Supplies, optionally, a read cache to use with the file.

    Completion - Supplies the async completion callback delegate.

    ParentAsync - Supplies an optional parent async context.

Return Value:

    None

--*/

{
    _CreateNew = CreateNew;
    _ReadCache = ReadCache;
    Start(ParentAsync, Completion);
}

void
KDiskBlockDevice::MountContext::OnStart()

/*++

Routine Description:

    This routine mounts the block device. It first creates the disk file, then sets the file size to the device size.

Arguments:

    None

Return Value:

    None

--*/

{
    KBlockFile::CreateDisposition disposition;

    if (_CreateNew)
    {
        disposition = KBlockFile::eCreateNew;
    }
    else
    {
        disposition = KBlockFile::eOpenExisting;
    }

    KAsyncContextBase::CompletionCallback callback(this, &KDiskBlockDevice::MountContext::CreateFileCompletion);
    ktl::StatusCode status;

    if (_BlockDevice->_UseSparseFile)
    {
        status = KBlockFile::CreateSparseFile(
            _BlockDevice->_FileName,                    // FileName
            _BlockDevice->_Attributes.IsWriteThrough,   // IsWriteThrough
            disposition,                                // Disposition
            _BlockDevice->_Options,                     // Create Options
            _File,                                      // File
            callback,                                   // Completion
            this,                                       // ParentAsync
            GetThisAllocator(),                         // Allocator
            _BlockDevice->_AllocationTag                // AllocationTag
            );
    }
    else {
        status = KBlockFile::Create(
            _BlockDevice->_FileName,                    // FileName
            _BlockDevice->_Attributes.IsWriteThrough,   // IsWriteThrough
            disposition,                                // Disposition
            _BlockDevice->_Options,                     // Create Options
            _File,                                      // File
            callback,                                   // Completion
            this,                                       // ParentAsync
            GetThisAllocator(),                         // Allocator
            _BlockDevice->_AllocationTag                // AllocationTag
            );
    }

    if (!K_ASYNC_SUCCESS(status))
    {
        Complete(status);
        return;
    }
}

void
KDiskBlockDevice::MountContext::CreateFileCompletion(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KAsyncContextBase& CompletingOperation
    )

/*++

Routine Description:

    This is the async completion routine for KBlockFile::Create().

Arguments:

    Parent - Supplies the parent async

    CompletingOperation - Supplies the async op that is completing.

Return Value:

    None

--*/

{
    KAssert(Parent == static_cast<KAsyncContextBase*>(this));
#if !DBG
    static_cast<void>(Parent);
#endif

    ktl::StatusCode status = CompletingOperation.Status();
    if (!ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }

    KAssert(_File);

    if (!_CreateNew)
    {
        // KBlockFile::eOpenExisting path; capture the file size

        if (_ReadCache)
        {
            status = KCachedBlockFile::Create(_BlockDevice->_Attributes.DeviceId, *_File, *_ReadCache, _BlockDevice->_CachedFile,
                    GetThisAllocator(), _BlockDevice->_AllocationTag, false);
            _BlockDevice->_File = nullptr;
        }
        else
        {
            _BlockDevice->_File = _File;
            _BlockDevice->_CachedFile = nullptr;
        }

        _BlockDevice->_Attributes.DeviceSize = _File->QueryFileSize();

        Complete(ktl::status::success);
        return;
    }

    //
    // Set the file size to the device size.
    //
    // NOTE: From this point on any failures must cause the file just created to be deleted
    KAsyncContextBase::CompletionCallback callback(this, &KDiskBlockDevice::MountContext::SetFileSizeCompletion);
    status = _File->SetFileSize(
        _BlockDevice->_Attributes.DeviceSize,   // FileSize
        callback,                               // Completion
        this                                    // ParentAsync
        );
    if (!K_ASYNC_SUCCESS(status))
    {
        CauseFileDeletion(status);
        return;
    }
}

void
KDiskBlockDevice::MountContext::SetFileSizeCompletion(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KAsyncContextBase& CompletingOperation
    )

/*++

Routine Description:

    This is the async completion routine for KBlockFile::Create().

Arguments:

    Parent - Supplies the parent async

    CompletingOperation - Supplies the async op that is completing.

Return Value:

    None

--*/

{
    KAssert(Parent == static_cast<KAsyncContextBase*>(this));
#if !DBG
    static_cast<void>(Parent);
#endif

    ktl::StatusCode status = CompletingOperation.Status();
    if (ktl::status::succeeded(status))
    {
        if (_ReadCache)
        {
            status = KCachedBlockFile::Create(_BlockDevice->_Attributes.DeviceId, *_File, *_ReadCache, _BlockDevice->_CachedFile,
                    GetThisAllocator(), _BlockDevice->_AllocationTag, _BlockDevice->_Attributes.NoCachingOnWrite);
            _BlockDevice->_File = nullptr;
        }
        else
        {
            _BlockDevice->_File = _File;
            _BlockDevice->_CachedFile = nullptr;
        }
    }

    if (!ktl::status::succeeded(status))
    {
        // SetSize (or cached file creation) failed!
        KAssert(_CreateNew);
        CauseFileDeletion(status);
        return;
    }

    Complete(status);
}

void
KDiskBlockDevice::MountContext::CauseFileDeletion(ktl::StatusCode StatusToCompleteWith)
//  Continued from SetFileSizeCompletion() OR CreateFileCompletion()
{
    KAssert(!ktl::status::succeeded(StatusToCompleteWith));
    KAssert(_CreateNew);
    _CreationFailureStatus = StatusToCompleteWith;

    _File->Close();
    _File.Reset();

    KAsyncContextBase::CompletionCallback callback(this, &KDiskBlockDevice::MountContext::DeleteFileCompletion);
    ktl::StatusCode status = KVolumeNamespace::DeleteFileOrDirectory(_BlockDevice->_FileName, GetThisAllocator(), callback, this);
    if (!K_ASYNC_SUCCESS(status))
    {
        // BUG, pengli, xxxxx, Add trace output of StatusToCompleteWith
        Complete(status);
        return;
    }

    // Continued @ DeleteFileCompletion()
}

void
KDiskBlockDevice::MountContext::DeleteFileCompletion(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KAsyncContextBase& CompletingOperation
    )
//  Continued from CauseFileDeletion()
{
    static_cast<void>(Parent);

    ktl::StatusCode status = CompletingOperation.Status();
    if (!ktl::status::succeeded(status))
    {
        // BUG, pengli, xxxxx, Add trace output of _CreationFailureStatus
        Complete(status);
        return;
    }

    Complete(_CreationFailureStatus);
}

KDiskBlockDevice::CachedReadContext::~CachedReadContext(
    )
{
    // Nothing.
}

KDiskBlockDevice::CachedReadContext::CachedReadContext(
    /* [in] */ KDiskBlockDevice& BlockDevice
    )
{
    SetConstructorStatus(Initialize(BlockDevice));
}

ktl::StatusCode
KDiskBlockDevice::CachedReadContext::Initialize(
    /* [in] */ KDiskBlockDevice& BlockDevice
    )
{
    ktl::StatusCode status;

    status = BlockDevice._CachedFile->AllocateRead(_ReadContext, BlockDevice._AllocationTag);

    if (!ktl::status::succeeded(status)) {
        return status;
    }

    _IoBuffer = NULL;
    _Phase = 0;

    return ktl::status::success;
}

void
KDiskBlockDevice::CachedReadContext::InitializeForRead(
    /* [in][out] */ KDiskBlockDevice& BlockDevice,
    /* [in] */ std::uint64_t Offset,
    /* [in] */ std::uint32_t Length,
    /* [in] */ bool ContiguousIoBuffer,
    /* [out] */ KIoBuffer::SPtr& IoBuffer
    )
{
    _BlockDevice = &BlockDevice;
    _Offset = Offset;
    _Length = Length;
    _ContiguousIoBuffer = ContiguousIoBuffer;
    _IoBuffer = &IoBuffer;
    _Phase = 1;
}

void
KDiskBlockDevice::CachedReadContext::OnStart(
    )
{
    ContinueRoutine(ktl::status::success);
}

void
KDiskBlockDevice::CachedReadContext::OnCancel(
    )
{
    _ReadContext->Cancel();
}

void
KDiskBlockDevice::CachedReadContext::OnReuse(
    )
{
    _ReadContext->Reuse();
    _BlockDevice = NULL;
}

void
KDiskBlockDevice::CachedReadContext::ContinueRoutine(
    /* [in] */ ktl::StatusCode LastStatus
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &CachedReadContext::AsyncCompletion);
    ktl::StatusCode status = LastStatus;
    KIoBuffer::SPtr ioBuffer;
    void* buffer;
    std::uint32_t offset;
    KIoBufferElement* ioBufferElement;
    std::uint32_t size;

    switch (_Phase) {
        case 1:
            KFatal(ktl::status::succeeded(status));

            _Phase = 2;

            //
            // Send the read down to the cached file.
            //

            status = _BlockDevice->_CachedFile->Read(KBlockFile::eForeground, _Offset, _Length, *_IoBuffer, completion, this,
                    _ReadContext.RawPtr());

            KFatal(status == ktl::status::pending);

            break;

        case 2:
            if (!ktl::status::succeeded(status)) {
                KTraceFailedAsyncRequest(status, this, 0, 0);
                Complete(status);
                break;
            }

            _Phase = 3;

            //
            // If a contigous request was made then verify that the result is contiguous, otherwise allocate and copy.
            //

            if (!_ContiguousIoBuffer || (*_IoBuffer)->QueryNumberOfIoBufferElements() == 1) {
                Complete(ktl::status::success);
                break;
            }

            status = KIoBuffer::CreateSimple(_Length, ioBuffer, buffer, GetThisAllocator(), _BlockDevice->_AllocationTag);

            if (!ktl::status::succeeded(status)) {
                KTraceFailedAsyncRequest(status, this, 0, 0);
                Complete(status);
                break;
            }

            offset = 0;

            for (ioBufferElement = (*_IoBuffer)->First(); ioBufferElement;
                    ioBufferElement = (*_IoBuffer)->Next(*ioBufferElement)) {

                size = ioBufferElement->QuerySize();

                KMemCpySafe((std::uint8_t*)buffer + offset, _Length - offset, ioBufferElement->GetBuffer(), size);

                offset += size;
            }

            KInvariant(offset == _Length);

            *_IoBuffer = ioBuffer;

            Complete(ktl::status::success);

            break;

        default:
            KFatal(false);
            break;

    }
}

void
KDiskBlockDevice::CachedReadContext::AsyncCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    ContinueRoutine(Async.Status());
}


KDiskBlockDevice::NonContiguousReadContext::~NonContiguousReadContext(
    )
{
    // Nothing.
}

KDiskBlockDevice::NonContiguousReadContext::NonContiguousReadContext(
    )
{
    Initialize();
}

void
KDiskBlockDevice::NonContiguousReadContext::Initialize(
    )
{
    _IoBuffer = nullptr;
    _AggregateIoBuffer = nullptr;
    _State = UninitializedForRead;
}

ktl::StatusCode
KDiskBlockDevice::NonContiguousReadContext::InitializeForRead(
    /* [in][out] */ KDiskBlockDevice& BlockDevice,
    /* [in] */ std::uint64_t Offset,
    /* [in] */ std::uint32_t ReadLength,
    /* [in] */ std::uint32_t BufferLength,
    /* [in][optional] */ KArray<KAsyncContextBase::SPtr>* BlockDeviceReadOps,
    /* [out] */ KIoBuffer::SPtr& IoBuffer
    )
{
    ktl::StatusCode status = ktl::status::success;
    std::uint32_t readCount;

    _BlockDevice = &BlockDevice;
    _Offset = Offset;
    _ReadLength = ReadLength;
    _BufferLength = BufferLength;
    _IoBuffer = &IoBuffer;
    _State = Initial;

    KFinally([&] {
        if (! ktl::status::succeeded(status))
        {
            _AggregateIoBuffer = nullptr;
            _BlockDevice = nullptr;
            _BlockDeviceReadOps.clear();
            _IoBuffers.clear();
        }
    });

    status = KIoBuffer::CreateEmpty(_AggregateIoBuffer, GetThisAllocator());
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        return status;
    }

    readCount = _ReadLength / _BufferLength;
    if ((readCount * _BufferLength) < _ReadLength)
    {
        readCount++;
    }

    if (BlockDeviceReadOps && BlockDeviceReadOps->Count() != readCount)
    {
        status = ktl::status::invalid_parameter;
        return status;
    }
    try
    {
        _BlockDeviceReadOps.resize(readCount);
        _IoBuffers.resize(readCount);
    }
    catch (const std::bad_alloc&)
    {
        status = ktl::status::insufficient_resources;
        return status;
    }
    for (std::uint32_t i = 0; i < readCount; ++i)
    {
        if (BlockDeviceReadOps) { _BlockDeviceReadOps[i] = (*BlockDeviceReadOps)[i]; }
        else
        {
            status = _BlockDevice->AllocateReadContext(_BlockDeviceReadOps[i], GetThisAllocationTag());
            if (!ktl::status::succeeded(status)) { return status; }
        }
    }

    return ktl::status::success;
}

void
KDiskBlockDevice::NonContiguousReadContext::OnStart(
    )
{
    KInvariant(_State == Initial);

    ContinueRoutine(ktl::status::success);
}

void
KDiskBlockDevice::NonContiguousReadContext::OnCancel(
    )
{
    for (std::uint32_t i = 0; i < _BlockDeviceReadOps.size(); i++)
    {
        _BlockDeviceReadOps[i]->Cancel();
    }
}

void
KDiskBlockDevice::NonContiguousReadContext::OnReuse(
    )
{
    for (std::uint32_t i = 0; i < _BlockDeviceReadOps.size(); i++)
    {
        _BlockDeviceReadOps[i]->Reuse();
    }

    _BlockDevice = nullptr;
    _IoBuffer = nullptr;
    _State = UninitializedForRead;
}

void
KDiskBlockDevice::NonContiguousReadContext::OnCompleted(
    )
{

    _BlockDeviceReadOps.clear();
    _IoBuffers.clear();
    _AggregateIoBuffer = nullptr;
    _BlockDevice = nullptr;
}


void
KDiskBlockDevice::NonContiguousReadContext::ContinueRoutine(
    /* [in] */ ktl::StatusCode LastStatus
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &NonContiguousReadContext::AsyncCompletion);
    ktl::StatusCode status = LastStatus;

    switch(_State)
    {
        case Initial:
        {
            std::uint32_t i;
            std::uint32_t readCount;
            std::uint32_t readSize;
            std::uint32_t lastReadSize;

            _FinalStatus = ktl::status::success;

            readCount = _BlockDeviceReadOps.size();
            readSize = _BufferLength;
            lastReadSize = _ReadLength - ( (readCount-1) * readSize );

            //
            // Advance state in case there is an error when starting
            // the read asyncs
            //
            _State = Reading;

            _OutstandingReads = 0;
            std::uint64_t offset = _Offset;
            for (i = 0; i < readCount-1; i++)
            {
                status = _BlockDevice->Read(offset, readSize, true, _IoBuffers[i], completion, this, _BlockDeviceReadOps[i]);
                if (! ktl::status::succeeded(status))
                {
                    _FinalStatus = status;
                    KTraceFailedAsyncRequest(_FinalStatus, this, _OutstandingReads, 0);

                    if (_OutstandingReads == 0)
                    {
                        Complete(_FinalStatus);
                    }

                    return;

                } else {
                    _OutstandingReads++;
                }

                offset += readSize;
            }

            status = _BlockDevice->Read(offset, lastReadSize, true, _IoBuffers[i], completion, this, _BlockDeviceReadOps[i]);
            if (! ktl::status::succeeded(status))
            {
                _FinalStatus = status;
                KTraceFailedAsyncRequest(_FinalStatus, this, _OutstandingReads, 0);

                if (_OutstandingReads == 0)
                {
                    Complete(_FinalStatus);
                    return;
                }
            } else {
                _OutstandingReads++;
            }

            offset += lastReadSize;

            break;
        }

        case Reading:
        {
            if (! ktl::status::succeeded(status))
            {
                _FinalStatus = status;
                KTraceFailedAsyncRequest(_FinalStatus, this, _OutstandingReads, 0);
            }

            _OutstandingReads--;
            if (_OutstandingReads > 0)
            {
                break;
            }

            // Fall through
            _State = AggregateReads;
        }

        case AggregateReads:
        {
            if (! ktl::status::succeeded(_FinalStatus))
            {
                KTraceFailedAsyncRequest(_FinalStatus, this, _OutstandingReads, 0);
                Complete(_FinalStatus);
                return;
            }

            for (std::uint32_t i = 0; i < _BlockDeviceReadOps.size(); i++)
            {
                _AggregateIoBuffer->AddIoBuffer(*(_IoBuffers[i]));
            }

            *_IoBuffer = std::move(_AggregateIoBuffer);

            Complete(ktl::status::success);

            break;
        }

        default:
        {
            KInvariant(false);
        }
    }
}

void
KDiskBlockDevice::NonContiguousReadContext::AsyncCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    ContinueRoutine(Async.Status());
}


void
KDiskBlockDevice::QueryDeviceAttributes(
    /* [out] */ DeviceAttributes& Attributes
    )

/*++

Routine Description:

    This routine queries the fixed device attributes.

Arguments:

    Attributes - Returns the attributes of the device

Return Value:

    None

--*/

{
    Attributes = _Attributes;
}


void
KDiskBlockDevice::QueryDeviceHandle(
    /* [out] */ void*& Handle
    )

/*++

Routine Description:

    This routine queries the fixed device underlying handle.

Arguments:

    Handle - Returns the borrowed KXM token of the device

Return Value:

    None

--*/

{
    _File->QueryFileHandle(Handle);
}


ktl::StatusCode
KDiskBlockDevice::AllocateFlushContext(
    /* [out] */ KAsyncContextBase::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine allocates an async context that can be used in KDiskBlockDevice::Flush().

Arguments:

    Async - Returns the allocated async context on success.

    AllocationTag - Supplies the allocation tag.

Return Value:

    NTSTATUS

--*/

{
    ktl::StatusCode status;
    KBlockFile::FlushContext::SPtr flushContext = nullptr;

    if (_File)
    {
        status = _File->AllocateFlush(flushContext, AllocationTag);
    }
    else
    {
        status = _CachedFile->AllocateFlush(flushContext, AllocationTag);
    }

    Async = up_cast<KAsyncContextBase>(flushContext);
    return status;
}

ktl::StatusCode
KDiskBlockDevice::AllocateTrimContext(
    /* [out] */ KAsyncContextBase::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
)

/*++

Routine Description:

This routine allocates an async context that can be used in KDiskBlockDevice::Trim().

Arguments:

Async - Returns the allocated async context on success.

AllocationTag - Supplies the allocation tag.

Return Value:

NTSTATUS

--*/

{
    ktl::StatusCode status;
    KBlockFile::TrimContext::SPtr trimContext = nullptr;

    if (_File)
    {
        status = _File->AllocateTrim(trimContext, AllocationTag);
    }
    else
    {
        status = ktl::status::not_supported;
    }

    Async = up_cast<KAsyncContextBase>(trimContext);

    return status;
}

ktl::StatusCode
KDiskBlockDevice::AllocateSetSystemIoPriorityHintContext(
    /* [out] */ KAsyncContextBase::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
)

/*++

Routine Description:

This routine allocates an async context that can be used in KDiskBlockDevice::Trim().

Arguments:

Async - Returns the allocated async context on success.

AllocationTag - Supplies the allocation tag.

Return Value:

NTSTATUS

--*/

{
    ktl::StatusCode status;
    KBlockFile::SetSystemIoPriorityHintContext::SPtr setSystemIoPriorityHintContext = nullptr;

    if (_File)
    {
        status = _File->AllocateSetSystemIoPriorityHint(setSystemIoPriorityHintContext, AllocationTag);
    }
    else
    {
        status = ktl::status::not_supported;
    }

    Async = up_cast<KAsyncContextBase>(setSystemIoPriorityHintContext);

    return status;
}

ktl::StatusCode
KDiskBlockDevice::AllocateQueryAllocationsContext(
    /* [out] */ KAsyncContextBase::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
)

/*++

Routine Description:

This routine allocates an async context that can be used in KDiskBlockDevice::QueryAllocations().

Arguments:

Async - Returns the allocated async context on success.

AllocationTag - Supplies the allocation tag.

Return Value:

NTSTATUS

--*/

{
    ktl::StatusCode status;
    KBlockFile::QueryAllocationsContext::SPtr queryAlocationsContext = nullptr;

    if (_File)
    {
        status = _File->AllocateQueryAllocations(queryAlocationsContext, AllocationTag);
    }
    else
    {
        status = ktl::status::not_supported;
    }

    Async = up_cast<KAsyncContextBase>(queryAlocationsContext);

    return status;
}

ktl::StatusCode
KDiskBlockDevice::Flush(
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncContextBase::SPtr Async
    )

/*++

Routine Description:

    This routine flushes the entire block device. It is analagous to the disk FLUSH command.

Arguments:

    Completion - Supplies the async completion callback delegate.

    ParentAsync - Supplies an optional parent async context.

    Async - Supplies an optional async context that is allocated through KDiskBlockDevice::AllocateFlushContext(),
        or reused from a previous context.

Return Value:

    Appropriate error code or STATUS_PENDING.

--*/

{
    ktl::StatusCode status;
    KBlockFile::FlushContext* flushContext = (KBlockFile::FlushContext*)Async.RawPtr();

    if (_File)
    {
        status = _File->Flush(Completion, ParentAsync, flushContext);
    }
    else
    {
        status = _CachedFile->Flush(Completion, ParentAsync, flushContext);
    }

    return status;
}

ktl::StatusCode
KDiskBlockDevice::Trim(
    /* [in] */ std::uint64_t TrimFrom,
    /* [in] */ std::uint64_t TrimToPlusOne,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncContextBase::SPtr Async
)

/*++

Routine Description:

    This routine trims allocations from a sparse file

Arguments:

    TrimFrom is the file offset to trim from

    TrimToPlusOne is the file offset that starts the block after the trim

    Completion - Supplies the async completion callback delegate.

    ParentAsync - Supplies an optional parent async context.

    Async - Supplies an optional async context that is allocated through KDiskBlockDevice::AllocateFlushContext(),
    or reused from a previous context.

Return Value:

    Appropriate error code or STATUS_PENDING.

--*/

{
    ktl::StatusCode status;
    KBlockFile::TrimContext* trimContext = (KBlockFile::TrimContext*)Async.RawPtr();

    if (_File)
    {
        status = _File->Trim(TrimFrom, TrimToPlusOne, Completion, ParentAsync, trimContext);
    }
    else
    {
        return(ktl::status::not_supported);
    }

    return status;
}

ktl::StatusCode
KDiskBlockDevice::SetSystemIoPriorityHint(
    /* [in] */ KBlockFile::SystemIoPriorityHint Hint,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncContextBase::SPtr Async
)

/*++

Routine Description:

    This routine trims allocations from a sparse file

Arguments:

    Hint is the Io priority hint to set for the file handle

    Completion - Supplies the async completion callback delegate.

    ParentAsync - Supplies an optional parent async context.

    Async - Supplies an optional async context that is allocated through KDiskBlockDevice::AllocateFlushContext(),
    or reused from a previous context.

Return Value:

    Appropriate error code or STATUS_PENDING.

--*/

{
    ktl::StatusCode status;
    KBlockFile::SetSystemIoPriorityHintContext* setSystemIoPriorityHintContext = (KBlockFile::SetSystemIoPriorityHintContext*)Async.RawPtr();

    if (_File)
    {
        status = _File->SetSystemIoPriorityHint(Hint, Completion, ParentAsync, setSystemIoPriorityHintContext);
    }
    else
    {
        return(ktl::status::not_supported);
    }

    return status;
}


ktl::StatusCode
KDiskBlockDevice::QueryAllocations(
    /* [in] */ std::uint64_t QueryFrom,
    /* [in] */ std::uint64_t Length,
    /* [in][out] */ std::vector<KBlockFile::AllocatedRange>& Results,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncContextBase::SPtr Async
)

/*++

Routine Description:

This routine trims allocations from a sparse file

Arguments:

    QueryFrom is the file offset to begin returning allocations

    Length is the size of the file region for which to return allocations

    Results returns with an array of allocation information

    Completion - Supplies the async completion callback delegate.

    ParentAsync - Supplies an optional parent async context.

    Async - Supplies an optional async context that is allocated through KDiskBlockDevice::AllocateFlushContext(),
    or reused from a previous context.

Return Value:

    Appropriate error code or STATUS_PENDING.

--*/

{
    ktl::StatusCode status;
    KBlockFile::QueryAllocationsContext* queryAllocationsContext = (KBlockFile::QueryAllocationsContext*)(Async.RawPtr());

    if (_File)
    {
        status = _File->QueryAllocations(QueryFrom, Length, Results, Completion, ParentAsync, queryAllocationsContext);
    }
    else
    {
        return(ktl::status::not_supported);
    }

    return status;
}

ktl::StatusCode
KDiskBlockDevice::SetSparseFile(
    /* [in] */ bool IsSparseFile
    )
{
    return(_File->SetSparseFile(IsSparseFile));
}

void
KDiskBlockDevice::Close()
{
    _File->Close();
}

ktl::StatusCode
KBlockDevice::CreateDiskBlockDevice(
    /* [in] */ const KGuid& DeviceId,
    /* [in] */ std::uint64_t DeviceSize,
    /* [in] */ bool IsWriteThrough,
    /* [in] */ bool CreateNew,
    /* [in] */ std::wstring_view FullyQualifiedDiskFileName,
    /* [out] */ KBlockDevice::SPtr& DeviceObject,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [in][optional] */ KReadCache* ReadCache,
    /* [in] */ bool NoCachingOnWrite,
    /* [in] */ bool UseSparseFile,
    /* [in] */ std::uint32_t ReadAheadSize,
    /* [in] */ KBlockFile::CreateOptions Options
    )

/*++

Routine Description:

    This routine creates a KDiskBlockDevice object.

Arguments:

    DeviceId - Supplies the logic ID of this block device.

    DeviceSize - Supplies the size of this device in bytes. It must be multiples of KBlockDevice::_BlockSize.

    IsWriteThrough - Indicates if writes to this device are all write-through.
        A 'TRUE' flag may be neccessary for correctness in certain scenarios, such as logging,
        but may have degraded write performance.

    CreateNew - Indicates if we want to create a new device, or open an existing one.

    FullyQualifiedDiskFileName - Supplies the fully qualified name of the file that provides storage for this device.
        For example, L"\\Device\\HarddiskVolume1\\myfile.dat" and L"\\??\\C:\\myfile.dat" are both fully qualified file names.
        See NtCreateFile() for more information of fully qualified file names.

    DeviceObject - Returns the created object on success.

    Completion - Supplies the async completion callback delegate.

    ParentAsync - Supplies an optional parent async context.

    AllocationTag - Supplies the default tag for internal allocations.

    Allocator - Supplies the default allocator.

    ReadCache - Supplies, optionally, a read cache to use with this block device.

    NoCachingOnWrite - Supplies whether or not to cache writes, if caching is enabled.

    UseSParseFile - if TRUE then underlying file is marked sparse

    ReadAheadSize - if 0 then no read ahead caching is performed. If > 0 then that number of bytes is used for the
                    read ahead bufffer. Reads will first try to be accomodated from the read ahead buffer but if not
                    within the read ahead buffer then a full read of the ReadAheadSize will be performed and then
                    the read satisfied from the read ahead buffer. The caller is responsible to ensure consistency of the
                    read ahead buffer if any writes are performed.

    CreateOptions - flags that affect how KBlockFile opens the underlying file

Return Value:

    Appropriate error code or STATUS_PENDING.

--*/

{
    DeviceObject = nullptr;

    KBlockDevice::SPtr deviceObject = _new(AllocationTag, Allocator) KDiskBlockDevice(
        DeviceId,
        DeviceSize,
        IsWriteThrough,
        FullyQualifiedDiskFileName,
        ReadCache,
        NoCachingOnWrite,
        UseSparseFile,
        ReadAheadSize,
        Options,
        AllocationTag
        );
    if (!deviceObject)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode status = deviceObject->Status();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    DeviceObject = std::move(deviceObject);

    KDiskBlockDevice* deviceObjectPtr = DeviceObject.DownCast<KDiskBlockDevice>();
    status = deviceObjectPtr->Mount(CreateNew, ReadCache, Completion, ParentAsync);
    return status;
}

ktl::StatusCode KDiskBlockDevice::CreateKReadAheadContextImp(
    /* [in] */ std::uint32_t ReadAheadSize,
    /* [out] */ KSharedPtr<KDiskBlockDevice::KReadAheadContextImp>& Context
    )
{
    ktl::StatusCode status;

    Context = nullptr;

    KDiskBlockDevice::KReadAheadContextImp::SPtr newReadAheadContext;
    newReadAheadContext = _new(GetThisAllocationTag(), GetThisAllocator()) KDiskBlockDevice::KReadAheadContextImp(*this, ReadAheadSize);

    if (!newReadAheadContext)
    {
        status = ktl::status::insufficient_resources;
        return(status);
    }

    status = newReadAheadContext->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = std::move(newReadAheadContext);

    return(ktl::status::success);
}

//
// KReadAheadContextImp
//
KDiskBlockDevice::KReadAheadContextImp::KReadAheadContextImp(
    /* [in] */ KDiskBlockDevice& BlockDevice,
    /* [in] */ std::uint32_t ReadAheadSize
    ) : _BlockDevice(&BlockDevice),
        _ReadAheadSize(ReadAheadSize)
{
    Invalidate((std::uint64_t)-1);
}

KDiskBlockDevice::KReadAheadContextImp::~KReadAheadContextImp()
{
    _ReadAheadBuffer = nullptr;
    _BlockDevice = nullptr;
}

void
KDiskBlockDevice::KReadAheadContextImp::Invalidate(
    std::uint64_t Offset
)
{
    //
    // Offset may be useful in the future when multiple read ahead buffers are cached
    //
    static_cast<void>(Offset);

    SetReadAheadBuffer(nullptr, std::numeric_limits<std::uint64_t>::max(), 0);
}

void
KDiskBlockDevice::KReadAheadContextImp::SetReadAheadBuffer(
    /* [in][optional] */ KIoBuffer* ReadAheadBuffer,
    /* [in] */ std::uint64_t BaseOffset,
    /* [in] */ std::uint64_t TopReadAheadOffset
    )
{
    K_LOCK_BLOCK(_Lock)
    {
        _ReadAheadBuffer = ReadAheadBuffer;
        _BaseOffset = BaseOffset;
        _TopReadAheadOffset = TopReadAheadOffset;
    }
}

void
KDiskBlockDevice::KReadAheadContextImp::UpdateReadAheadBuffer(
    /* [in] */ KIoBuffer& ReadAheadBuffer,
    /* [in] */ std::uint64_t BaseOffset,
    /* [in] */ std::uint64_t TopReadAheadOffset
    )
{
    K_LOCK_BLOCK(_Lock)
    {
        if (_BaseOffset == BaseOffset)
        {
            _ReadAheadBuffer = &ReadAheadBuffer;
            _BaseOffset = BaseOffset;
            _TopReadAheadOffset = TopReadAheadOffset;
        }
    }
}

ktl::StatusCode
KDiskBlockDevice::KReadAheadContextImp::TryGetFromReadAheadBuffer(
    /* [in] */ std::uint64_t Offset,
    /* [in] */ std::uint32_t Length,
    /* [out] */ KIoBuffer::SPtr& IoBuffer
)
{
    ktl::StatusCode status = ktl::status::not_found;
    std::uint64_t topReadOffset = Offset + Length;
    KIoBuffer::SPtr ioBuffer;

    K_LOCK_BLOCK(_Lock)
    {
        if ((_ReadAheadBuffer) &&
            (Offset >= _BaseOffset) &&
            (topReadOffset <= _TopReadAheadOffset))
        {
            status = KIoBuffer::CreateEmpty(ioBuffer, GetThisAllocator(), GetThisAllocationTag());
            if (ktl::status::succeeded(status))
            {
                std::uint32_t startingOffset = (std::uint32_t)(Offset - _BaseOffset);
                status = ioBuffer->AddIoBufferReference(*_ReadAheadBuffer, startingOffset, Length, GetThisAllocationTag());
                if (ktl::status::succeeded(status))
                {
                    IoBuffer = ioBuffer;
                }
                else {
                    KTraceFailedAsyncRequest(status, (KAsyncContextBase*)this, Offset, Length);
                }
            }
            else {
                KTraceFailedAsyncRequest(status, (KAsyncContextBase*)this, Offset, Length);
            }

            KInvariant(status != ktl::status::not_found);
        }
    }

    return(status);
}

bool
KDiskBlockDevice::KReadAheadContextImp::InvalidateReadAheadIfNeeded(
    /* [in] */ std::uint64_t Offset,
    /* [in] */ std::uint32_t Length
)
{
    std::uint64_t topReadOffset = Offset + Length;
    bool isInBuffer = false;

    K_LOCK_BLOCK(_Lock)
    {
        //
        // Only invalidate when write collides with current read ahead
        //
        isInBuffer = ((Offset >= _BaseOffset) && (Offset < _TopReadAheadOffset) ||
                      ((topReadOffset > _BaseOffset) && ((topReadOffset <= _TopReadAheadOffset))));
        if (isInBuffer)
        {
            _ReadAheadBuffer = nullptr;
            _BaseOffset = std::numeric_limits<std::uint64_t>::max();
            _TopReadAheadOffset = 0;
        }
    }

    return(isInBuffer);
}

//
// KReadAheadContextOp
//
ktl::StatusCode
KDiskBlockDevice::AllocateReadContext(
    /* [out] */ KAsyncContextBase::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine allocates an async context that can be used in KDiskBlockDevice::Read().

Arguments:

    Async - Returns the allocated async context on success.

    AllocationTag - Supplies the allocation tag.

Return Value:

    NTSTATUS

--*/

{
    ktl::StatusCode status;

    Async = nullptr;

    if (_File)
    {
        KDiskBlockDevice::KReadAheadContextOp::SPtr readAheadContextOp;

        status = CreateKReadAheadContextOp(readAheadContextOp);
        if (!ktl::status::succeeded(status))
        {
            return(status);
        }

        status = _File->AllocateTransfer(readAheadContextOp->_TransferContext, AllocationTag);

        if (ktl::status::succeeded(status))
        {
            Async = up_cast<KAsyncContextBase>(readAheadContextOp);
        }
    }
    else
    {
        KDiskBlockDevice::CachedReadContext::SPtr readContext;

        readContext = _new(AllocationTag, GetThisAllocator()) KDiskBlockDevice::CachedReadContext(*this);

        if (readContext) {
            status = readContext->Status();
        } else {
            status = ktl::status::insufficient_resources;
        }

        if (ktl::status::succeeded(status))
        {
            Async = up_cast<KAsyncContextBase>(readContext);
        }
    }

    return status;
}


ktl::StatusCode
KDiskBlockDevice::AllocateNonContiguousReadContext(
    /* [out] */ KAsyncContextBase::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine allocates an async context that can be used in
    KDiskBlockDevice::ReadNonContiguous().

Arguments:

    Async - Returns the allocated async context on success.

    AllocationTag - Supplies the allocation tag.

Return Value:

    NTSTATUS

--*/

{
    ktl::StatusCode status;

    Async = nullptr;

    KDiskBlockDevice::NonContiguousReadContext::SPtr readContext;

    readContext = _new(AllocationTag, GetThisAllocator()) KDiskBlockDevice::NonContiguousReadContext();

    if (readContext) {
        status = readContext->Status();
    } else {
        status = ktl::status::insufficient_resources;
    }

    if (ktl::status::succeeded(status))
    {
        Async = up_cast<KAsyncContextBase>(readContext);
    }

    return status;
}

ktl::StatusCode
KDiskBlockDevice::CreateKReadAheadContextOp(
    /* [out] */ KSharedPtr<KDiskBlockDevice::KReadAheadContextOp>& Context
)
{
    ktl::StatusCode status;

    Context = nullptr;

    KSharedPtr<KDiskBlockDevice::KReadAheadContextOp> context;
    context = _new(GetThisAllocationTag(), GetThisAllocator()) KDiskBlockDevice::KReadAheadContextOp(*this);

    if (!context)
    {
        status = ktl::status::insufficient_resources;
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = std::move(context);

    return(ktl::status::success);
}

ktl::StatusCode
KDiskBlockDevice::Read(
    /* [in] */ std::uint64_t Offset,
    /* [in] */ std::uint32_t Length,
    /* [in] */ bool ContiguousIoBuffer,
    /* [out] */ KIoBuffer::SPtr& IoBuffer,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncContextBase::SPtr Async
    )

/*++

Routine Description:

    This routine reads a region of the block device to an IO_BUFFER. The IO_BUFFER is created by KDiskBlockDevice.
    Once its ref count drops to zero, it will release all its memory.

    The caller can use the 'ContiguousIoBuffer' flag to control the cardinality
    of the output IO buffer. It is normally simpler to use one piece of
    virtually contiguous buffer. However, be aware that KBlockDevice abstraction may be
    implemented with internal caching; some part of the data may be read from
    the cache and others are read from external storage. If 'ContiguousIoBuffer' is TRUE,
    it may force memory allocation and copy to merge multiple buffers into one
    virtually contiguous buffer.

Arguments:

    Offset - Supplies the offset to read. It must be multiples of KBlockDevice::_BlockSize.

    Length - Supplies the length to read. It must be multiples of KBlockDevice::_BlockSize.

    ContiguousIoBuffer - If this flag is TRUE, the returned IoBuffer only
        contains a single IO buffer element. Otherwise, it may contain
        multiple IO buffer elements.

    IoBuffer - Returns the IO buffer that is read from the device.

    Completion - Supplies the async completion callback delegate.

    ParentAsync - Supplies an optional parent async context.

    Async - Supplies an optional async context that is allocated through KDiskBlockDevice::AllocateTransferContext(),
        or reused from a previous context.

Return Value:

    Appropriate error code or STATUS_PENDING.

--*/

{
    ktl::StatusCode status;
    void* buffer;

    KAssert(Offset % KBlockDevice::_BlockSize == 0);
    KAssert(Length % KBlockDevice::_BlockSize == 0);

    if (Offset + Length > _Attributes.DeviceSize)
    {
        status = ktl::status::invalid_parameter;
        return status;
    }

    #ifdef TRACE_BLOCK_DEVICE_IO
    KDbgPrintf("Device READ: Offset = %x, Length = %x\n", Offset, Length);
    #endif

    if (_File)
    {
        KDiskBlockDevice::KReadAheadContextOp::SPtr readAheadContextOp;
        KBlockFile::TransferContext* transferContext;

        readAheadContextOp = down_cast<KDiskBlockDevice::KReadAheadContextOp, KAsyncContextBase>(Async);

        if (readAheadContextOp)
        {
            transferContext = readAheadContextOp->_TransferContext.RawPtr();
        }
        else
        {
            transferContext = nullptr;
        }

        //
        // Ignore the 'ContiguousIoBuffer' flag. For disk file based 'block device',
        // there is no caching at the block device layer for now. We always allocate a
        // single piece of buffer.
        //

        static_cast<void>(ContiguousIoBuffer);

        if ((IsReadAheadEnabled()) && (IsReadAheadEligible(Offset, Length)))
        {
            //
            // If we are doing read ahead then fork off to that
            // functionality
            //
            if (!readAheadContextOp)
            {
                status = CreateKReadAheadContextOp(readAheadContextOp);
                if (!ktl::status::succeeded(status))
                {
                    return(status);
                }
            }

            readAheadContextOp->Reuse();

            readAheadContextOp->StartRead(
                Offset,                     // Offset
                Length,                     // Length
                IoBuffer,                   // Result data
                Completion,                 // Completion
                ParentAsync                // ParentAsync
                );
            status = ktl::status::pending;
        }
        else
        {
            status = KIoBuffer::CreateSimple(Length, IoBuffer, buffer, GetThisAllocator());
            if (!ktl::status::succeeded(status))
            {
                KTraceFailedAsyncRequest(status, nullptr, 0, Length);
                IoBuffer = nullptr;
                return status;
            }

            status = _File->Transfer(
                KBlockFile::eForeground,    // Priority
                KBlockFile::eRead,          // Type
                Offset,                     // Offset
                buffer,                     // Buffer
                Length,                     // Length
                Completion,                 // Completion
                ParentAsync,                // ParentAsync
                transferContext             // Async
                );
        }
    }
    else
    {
        KDiskBlockDevice::CachedReadContext::SPtr readContext;

        if (Async) {

            readContext = Async.DownCast<KDiskBlockDevice::CachedReadContext>();

            if (readContext->Status() != K_STATUS_NOT_STARTED) {
                readContext->Reuse();
            }

        } else {

            readContext = _new(_AllocationTag, GetThisAllocator()) KDiskBlockDevice::CachedReadContext(*this);

            if (readContext)
            {
                status = readContext->Status();
            }
            else
            {
                status = ktl::status::insufficient_resources;
            }

            if (!ktl::status::succeeded(status))
            {
                return status;
            }
        }

        readContext->InitializeForRead(*this, Offset, Length, ContiguousIoBuffer, IoBuffer);
        readContext->Start(ParentAsync, Completion);

        status = ktl::status::pending;
    }

    return status;
}


ktl::StatusCode
KDiskBlockDevice::ReadNonContiguous(
    /* [in] */ std::uint64_t Offset,
    /* [in] */ std::uint32_t ReadLength,
    /* [in] */ std::uint32_t BufferLength,
    /* [out] */ KIoBuffer::SPtr& IoBuffer,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncContextBase::SPtr Async,
    /* [in][optional] */ KArray<KAsyncContextBase::SPtr>* const BlockDeviceReadOps
    )
/*++

Routine Description:

    This routine reads a region of the block device to an non contiguous KIoBuffer.
    The KIoBuffer is created by KDiskBlockDevice.
    Once its ref count drops to zero, it will release all its memory.

    The purpose of this method is to read a large region of a disk
    block device into a non contiguous KIoBuffer as a way to mitigate
    issues when large contiguous memory blocks are not available due to
    pool fragmentation.

Arguments:

    Offset - Supplies the offset to read. It must be multiples of KBlockDevice::_BlockSize.

    ReadLength - Supplies the length to read. It must be multiples of KBlockDevice::_BlockSize.

    BufferLength - Supplies the length of each KIoBufferElement

    IoBuffer - Returns the IO buffer that is read from the device.

    Completion - Supplies the async completion callback delegate.

    ParentAsync - Supplies an optional parent async context.

    Async - Supplies an optional async context that is allocated through KDiskBlockDevice::AllocateNonContiguousReadContext(),
        or reused from a previous context.

    BlockDeviceReadOps - Supplies an array of read contexts allocated through KBlockDevice::AllocateTransferContext
        If present then the number of Ops in the array must be consistent with the ReadLength and BufferLength

Return Value:

    Appropriate error code or STATUS_PENDING.

--*/
{
    ktl::StatusCode status;

    KAssert(Offset % KBlockDevice::_BlockSize == 0);
    KAssert(ReadLength % KBlockDevice::_BlockSize == 0);
    KAssert(BufferLength % KBlockDevice::_BlockSize == 0);

    if (Offset + ReadLength > _Attributes.DeviceSize)
    {
        status = ktl::status::invalid_parameter;
        return status;
    }

    #ifdef TRACE_BLOCK_DEVICE_IO
    KDbgPrintf("Device READNonContiguous: Offset = %x, Length = %x\n", Offset, Length);
    #endif

    //
    // Ensure allocation of NonContiguousReadContext
    //
    KDiskBlockDevice::NonContiguousReadContext::SPtr readContext;
    readContext = down_cast<KDiskBlockDevice::NonContiguousReadContext, KAsyncContextBase>(Async);
    if (! readContext)
    {
        readContext = _new(GetThisAllocationTag(), GetThisAllocator()) KDiskBlockDevice::NonContiguousReadContext();

        if (readContext) {
            status = readContext->Status();
        } else {
            status = ktl::status::insufficient_resources;
        }

        if (! ktl::status::succeeded(status))
        {
            return status;
        }
    }

    //
    // Initialize and start NonContiguousReadContext
    readContext->Reuse();
    status = readContext->InitializeForRead(*this, Offset, ReadLength, BufferLength, BlockDeviceReadOps, IoBuffer);
    if (! ktl::status::succeeded(status))
    {
        return status;
    }

    readContext->Start(ParentAsync, Completion);

    status = ktl::status::pending;

    return status;
}


KDiskBlockDevice::KReadAheadContextOp::KReadAheadContextOp(
    /* [in] */ KDiskBlockDevice& BlockDevice
    ) : _BlockDevice(&BlockDevice)
{
}

KDiskBlockDevice::KReadAheadContextOp::~KReadAheadContextOp()
{
}

void
KDiskBlockDevice::KReadAheadContextOp::OnReuse()
{
    _Length = 0;
    _Offset = 0;
    _IoBuffer = nullptr;
}

void
KDiskBlockDevice::KReadAheadContextOp::OnCancel()
{
}

void
KDiskBlockDevice::KReadAheadContextOp::OnCompleted()
{
}

void KDiskBlockDevice::KReadAheadContextOp::ReadCompleted(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);

    ktl::StatusCode status = Async.Status();
    KDiskBlockDevice::KReadAheadContextImp::SPtr readAheadContextImp = _BlockDevice->_ReadAheadContext;

    if (ktl::status::succeeded(status))
    {
        //
        // Update this read ahead buffer into the ReadAheadContext if
        // it has not been invalidated by an intersecting write or a
        // parallel read
        //
        readAheadContextImp->UpdateReadAheadBuffer(*_ReadAheadBufferInProgress, _Offset, (_Offset + _ReadAheadBufferInProgress->QuerySize()));

        //
        // Return data requested by caller
        //
        KIoBuffer::SPtr ioBuffer;
        status = KIoBuffer::CreateEmpty(ioBuffer, GetThisAllocator(), GetThisAllocationTag());
        if (ktl::status::succeeded(status))
        {
            status = ioBuffer->AddIoBufferReference(*_ReadAheadBufferInProgress, 0, _Length, GetThisAllocationTag());
            if (ktl::status::succeeded(status))
            {
                *_IoBuffer = ioBuffer;
                status = ktl::status::success;
            }
            else
            {
                KTraceFailedAsyncRequest(status, this, _Offset, _Length);
            }
        }
        else
        {
            KTraceFailedAsyncRequest(status, this, _Offset, _Length);
        }
        _ReadAheadBufferInProgress = nullptr;
    }
    else
    {
        if (_ReadAheadBufferInProgress->QuerySize() > _Length)
        {
            KTraceFailedAsyncRequest(status, this, _Offset, readAheadContextImp->_ReadAheadSize);

            //
            // If the read with readahead failed then we retry the read for exactly what the caller wanted. It is
            // possible that the file does not actually have the data that the read ahead is looking for
            //
            void* buffer;

            _ReadAheadBufferInProgress = nullptr;
            status = KIoBuffer::CreateSimple(_Length, _ReadAheadBufferInProgress, buffer, GetThisAllocator());
            if (ktl::status::succeeded(status))
            {
                KAsyncContextBase::CompletionCallback completion(this, &KDiskBlockDevice::KReadAheadContextOp::ReadCompleted);

                status = _BlockDevice->_File->Transfer(
                    KBlockFile::eForeground,    // Priority
                    KBlockFile::eRead,          // Type
                    _Offset,                     // Offset
                    buffer,                     // Buffer
                    _Length,                     // Length
                    completion,                 // Completion
                    this,                // ParentAsync
                    _TransferContext.RawPtr()             // Async
                    );

                if (!ktl::status::succeeded(status))
                {
                    KTraceFailedAsyncRequest(status, this, _Offset, _Length);
                    Complete(status);
                }
                return;
            }
            else
            {
                KTraceFailedAsyncRequest(status, this, _Offset,_Length);
            }
        }
        else
        {
            //
            // Even though we read just what the caller asked for, it still failed. Return
            // the bad news back
            //
            KTraceFailedAsyncRequest(status, this, _Offset, _Length);
        }
    }

    Complete(status);
}

void
KDiskBlockDevice::KReadAheadContextOp::OnStart()
{
    ktl::StatusCode status;
    KDiskBlockDevice::KReadAheadContextImp::SPtr readAheadContextImp = _BlockDevice->_ReadAheadContext;


    KInvariant((_Offset % KBlockFile::BlockSize) == 0);
    KInvariant((_Length % KBlockFile::BlockSize) == 0);
    KInvariant(_IoBuffer != nullptr);

    *_IoBuffer = nullptr;

    status = readAheadContextImp->TryGetFromReadAheadBuffer(_Offset, _Length, *_IoBuffer);

    if (status == ktl::status::not_found)
    {
        //
        // This was not in the read ahead buffer so read the buffer needed
        //
        void* buffer;

        status = KIoBuffer::CreateSimple(readAheadContextImp->_ReadAheadSize, _ReadAheadBufferInProgress, buffer, GetThisAllocator());
        if (ktl::status::succeeded(status))
        {
            //
            // Set the readahead to the buffer we are reading now. Note
            // that the IoBuffer is null since we haven't finished
            // reading it yet. If no intervening write for this region
            // is encountered while the read is in flight then the
            // completion routine will save the readahead. If an
            // intervening write does occur then the readahead will not
            // be saved as we will not know if its data is stale or not.
            //
            // Note that an intervening read could also flow through
            // this codepath and potentially also set the
            // KReadAheadContext which would also invalidate this read.
            // A potential optimization would be to detect this case
            // and the second read not overwrite the KReadAheadContext
            // but instead just do the write as the user requested. Or
            // the KReadAheadContext could keep multiple readahead
            // buffers.
            //
            readAheadContextImp->SetReadAheadBuffer(nullptr, _Offset, (_Offset + _ReadAheadBufferInProgress->QuerySize()));

            KAsyncContextBase::CompletionCallback completion(this, &KDiskBlockDevice::KReadAheadContextOp::ReadCompleted);

            status = _BlockDevice->_File->Transfer(
                KBlockFile::eForeground,    // Priority
                KBlockFile::eRead,          // Type
                _Offset,                     // Offset
                buffer,                     // Buffer
                readAheadContextImp->_ReadAheadSize,                     // Length
                completion,                 // Completion
                this,
                _TransferContext.RawPtr()             // Async
                );

            if (!ktl::status::succeeded(status))
            {
                KTraceFailedAsyncRequest(status, this, _Offset, readAheadContextImp->_ReadAheadSize);
                Complete(status);
            }

            return;
        }
        else
        {
            KTraceFailedAsyncRequest(status, this, _Offset, readAheadContextImp->_ReadAheadSize);
        }
    }

    Complete(status);
}

void
KDiskBlockDevice::KReadAheadContextOp::StartRead(
    /* [in] */ std::uint64_t Offset,
    /* [in] */ std::uint32_t Length,
    /* [out] */ KIoBuffer::SPtr& IoBuffer,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync
    )
{
    _Offset = Offset;
    _Length = Length;
    _IoBuffer = &IoBuffer;

    Start(ParentAsync, Completion);
}


//
// WriteAheadContextOp
//
ktl::StatusCode
KDiskBlockDevice::AllocateWriteContext(
    /* [out] */ KAsyncContextBase::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine allocates an async context that can be used in KDiskBlockDevice::Write().

Arguments:

    Async - Returns the allocated async context on success.

    AllocationTag - Supplies the allocation tag.

Return Value:

    NTSTATUS

--*/

{
    ktl::StatusCode status;

    Async = nullptr;

    if (_File)
    {
        KBlockFile::TransferContext::SPtr transferContext;

        status = _File->AllocateTransfer(transferContext, AllocationTag);

        if (! ktl::status::succeeded(status))
        {
            return(status);
        }

        if (IsReadAheadEnabled())
        {
            KDiskBlockDevice::KWriteAheadContextOp::SPtr writeAheadContextOp;

            status = CreateKWriteAheadContextOp(writeAheadContextOp);
            if (!ktl::status::succeeded(status))
            {
                return(status);
            }

            writeAheadContextOp->_TransferContext = std::move(transferContext);

            Async = up_cast<KAsyncContextBase>(writeAheadContextOp);
        } else {
            Async = up_cast<KAsyncContextBase>(transferContext);
        }
    }
    else
    {
        KCachedBlockFile::TransferContext::SPtr transferContext;

        status = _CachedFile->AllocateTransfer(transferContext, AllocationTag);

        if (ktl::status::succeeded(status))
        {
            Async = up_cast<KAsyncContextBase>(transferContext);
        }
    }

    return status;
}

ktl::StatusCode
KDiskBlockDevice::CreateKWriteAheadContextOp(
    /* [out] */ KSharedPtr<KDiskBlockDevice::KWriteAheadContextOp>& Context
)
{
    ktl::StatusCode status;

    Context = nullptr;

    KSharedPtr<KDiskBlockDevice::KWriteAheadContextOp> context;
    context = _new(GetThisAllocationTag(), GetThisAllocator()) KDiskBlockDevice::KWriteAheadContextOp(*this);

    if (!context)
    {
        status = ktl::status::insufficient_resources;
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = std::move(context);

    return(ktl::status::success);
}

ktl::StatusCode
KDiskBlockDevice::Write(
/* [in] */ std::uint64_t Offset,
/* [in] */ KIoBuffer& IoBuffer,
/* [in] */ KAsyncContextBase::CompletionCallback Completion,
/* [in][optional] */ KAsyncContextBase* const ParentAsync,
/* [in][optional] */ KAsyncContextBase::SPtr Async
)
{
    ktl::StatusCode status;

    status = Write(
        KBlockFile::eForeground,    // Priority
        KBlockFile::SystemIoPriorityHint::eNotDefined,
        Offset,
        IoBuffer,
        Completion,
        ParentAsync,
        Async
        );

    return(status);
}

ktl::StatusCode
KDiskBlockDevice::Write(
    /* [in] */ KBlockFile::IoPriority IoPriority,
    /* [in] */ std::uint64_t Offset,
    /* [in] */ KIoBuffer& IoBuffer,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncContextBase::SPtr Async
    )
{
    ktl::StatusCode status;

    status = Write(
        IoPriority,
        KBlockFile::SystemIoPriorityHint::eNotDefined,
        Offset,
        IoBuffer,
        Completion,
        ParentAsync,
        Async
        );

    return(status);
}

ktl::StatusCode
KDiskBlockDevice::Write(
    /* [in] */ KBlockFile::IoPriority IoPriority,
    /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
    /* [in] */ std::uint64_t Offset,
    /* [in] */ KIoBuffer& IoBuffer,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncContextBase::SPtr Async
    )

/*++

Routine Description:

    This routine writes an entire IO_BUFFER to a region of the block device.

Arguments:

    IoPriority - Specifies which queue the write should be placed -
                 foreground or background queue.

    IoPriorityHint - Specifies which Io priority hint to specify when
                     the write IRP is passed to the storage driver.

    Offset - Supplies the offset to write. It must be multiples of KBlockDevice::_BlockSize.

    IoBuffer - Supplies the IO buffer to write.

    Completion - Supplies the async completion callback delegate.

    ParentAsync - Supplies an optional parent async context.

    Async - Supplies an optional async context that is allocated through KDiskBlockDevice::AllocateTransferContext(),
        or reused from a previous context.

Return Value:

    Appropriate error code or STATUS_PENDING.

--*/

{
    ktl::StatusCode status;

    #if DBG

    std::uint32_t length = IoBuffer.QuerySize();

    KAssert(Offset % KBlockDevice::_BlockSize == 0);
    KAssert(length % KBlockDevice::_BlockSize == 0);
    KAssert(Offset + length <= _Attributes.DeviceSize);

    #ifdef TRACE_BLOCK_DEVICE_IO
    KDbgPrintf("Device WRITE: Offset = %x, Length = %x\n", Offset, length);
    #endif

    #endif

    if (_File)
    {
        if (IsReadAheadEnabled())
        {
            KDiskBlockDevice::KWriteAheadContextOp::SPtr writeAheadContextOp;

            writeAheadContextOp = down_cast<KDiskBlockDevice::KWriteAheadContextOp, KAsyncContextBase>(Async);

            if (! writeAheadContextOp)
            {
                status = CreateKWriteAheadContextOp(writeAheadContextOp);
                if (! ktl::status::succeeded(status))
                {
                    return(status);
                }
            }

            //
            // Read ahead is enabled so start the async that will perform the write.
            //
            writeAheadContextOp->Reuse();

            writeAheadContextOp->StartWrite(
                IoPriority,
                IoPriorityHint,             // System io priority hint
                Offset,
                IoBuffer,
                Completion,                 // Completion
                ParentAsync                // ParentAsync
                );
            status = ktl::status::pending;
        }
        else
        {
            //
            // No read ahead so pass onward
            //
            KBlockFile::TransferContext* transferContext = down_cast<KBlockFile::TransferContext, KAsyncContextBase>(Async);

            status = _File->Transfer(
                IoPriority,                 // Priority
                IoPriorityHint,             // System io priority hint
                KBlockFile::eWrite,         // Type
                Offset,                     // Offset
                IoBuffer,                   // IoBuffer
                Completion,                 // Completion
                ParentAsync,                // ParentAsync
                transferContext             // Async
                );
        }
    }
    else
    {
        KCachedBlockFile::TransferContext* transferContext = Async.DownCast<KCachedBlockFile::TransferContext>();

        status = _CachedFile->Write(
            KBlockFile::eForeground,    // Priority
            Offset,                     // Offset
            IoBuffer,                   // IoBuffer
            Completion,                 // Completion
            ParentAsync,                // ParentAsync
            transferContext             // Async
            );
    }

    return status;
}

KDiskBlockDevice::KWriteAheadContextOp::KWriteAheadContextOp(
    /* [in] */ KDiskBlockDevice& BlockDevice
    ) : _BlockDevice(&BlockDevice)
{
}

KDiskBlockDevice::KWriteAheadContextOp::~KWriteAheadContextOp()
{
}

void
KDiskBlockDevice::KWriteAheadContextOp::OnReuse()
{
    _Offset = 0;
    _IoBuffer = nullptr;
}

void
KDiskBlockDevice::KWriteAheadContextOp::OnCancel()
{
}

void
KDiskBlockDevice::KWriteAheadContextOp::OnCompleted()
{
}

void KDiskBlockDevice::KWriteAheadContextOp::WriteCompleted(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);

    ktl::StatusCode status = Async.Status();

    if (ktl::status::succeeded(status))
    {
        //
        // See if we need to invalidate the current readahead context
        //
        KDiskBlockDevice::KReadAheadContextImp::SPtr readAheadContext = _BlockDevice->_ReadAheadContext;
        bool invalidateReadAhead;

        invalidateReadAhead = readAheadContext->InvalidateReadAheadIfNeeded(_Offset, _Length);
    }
    else
    {
        KTraceFailedAsyncRequest(status, this, _Offset, _Length);
    }

    Complete(status);
}

void
KDiskBlockDevice::KWriteAheadContextOp::OnStart()
{
    ktl::StatusCode status;

    //
    // Let the write happen as any invalidation should occur on the
    // completion of the write.
    //
    KAsyncContextBase::CompletionCallback completion(this, &KDiskBlockDevice::KWriteAheadContextOp::WriteCompleted);

    status = _BlockDevice->_File->Transfer(
        _IoPriority,                 // Priority
        _IoPriorityHint,             // System Io priority hint
        KBlockFile::eWrite,         // Type
        _Offset,                     // Offset
        *_IoBuffer,                   // IoBuffer
        completion,                 // Completion
        this,                      // ParentAsync
        _TransferContext.RawPtr()             // Async
        );
}

void
KDiskBlockDevice::KWriteAheadContextOp::StartWrite(
    /* [in] */ KBlockFile::IoPriority IoPriority,
    /* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
    /* [in] */ std::uint64_t Offset,
    /* [in] */ KIoBuffer& IoBuffer,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync
    )
{
    _IoPriority = IoPriority;
    _Offset = Offset;
    _IoBuffer = &IoBuffer;
    _IoPriorityHint = IoPriorityHint;
    _Length = _IoBuffer ? _IoBuffer->QuerySize() : 0;

    Start(ParentAsync, Completion);
}


//
// RamBlockDevice
//
ktl::StatusCode
KBlockDevice::CreateRamBlockDevice(
    /* [in] */ const KGuid& DeviceId,
    /* [in] */ std::uint64_t DeviceSize,
    /* [out] */ KBlockDevice::SPtr& DeviceObject,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
    )

/*++

Routine Description:

    This routine creates a RAM-based KBlockDevice object.

Arguments:

    DeviceId - Supplies the logic ID of this block device.

    DeviceSize - Supplies the size of this device in bytes. It must be multiples of KBlockDevice::_BlockSize.

    DeviceObject - Returns the created object on success.

    Completion - Supplies the async completion callback delegate.

    ParentAsync - Supplies an optional parent async context.

    AllocationTag - Supplies the default tag for internal allocations.

    Allocator - Supplies the default allocator.

Return Value:

    Appropriate error code or STATUS_PENDING.

--*/

{
    static_cast<void>(DeviceId);
    static_cast<void>(DeviceSize);
    static_cast<void>(DeviceObject);
    static_cast<void>(Completion);
    static_cast<void>(ParentAsync);
    static_cast<void>(Allocator);
    static_cast<void>(AllocationTag);

    return ktl::status::not_implemented;
}
