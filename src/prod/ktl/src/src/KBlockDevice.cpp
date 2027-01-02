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

module opensf.ktl.blockdevice;
import std;
import opensf.ktl.scope_exit;
import opensf.ktl.volume;
import opensf.ktl.trace;

//
// A block device implemented on top of a KBlockFile object.
//


class KDiskBlockDevice final : public KBlockDevice
{
    friend void ::_delete<KDiskBlockDevice>(KDiskBlockDevice*);
    ~KDiskBlockDevice() override;

public:
    using SPtr = KSharedPtr<KDiskBlockDevice>;
    using CSPtr = KSharedPtr<KDiskBlockDevice const>;

    KDiskBlockDevice(
        /* [in] */ const KGuid& DeviceId,
        /* [in] */ std::uint64_t DeviceSize,
        /* [in] */ bool IsWriteThrough,
        /* [in] */ std::wstring_view FullyQualifiedDiskFileName,
        /* [in] */ bool UseSparseFile,
        /* [in] */ KBlockFile::CreateOptions Options,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        );

    ktl::StatusCode
    Mount(
        /* [in] */ bool CreateNew,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr
        );

    void
    QueryDeviceAttributes(
        /* [out] */ DeviceAttributes& Attributes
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
    class MountContext;
    class NonContiguousReadContext;

    DeviceAttributes _Attributes;
    KBlockFile::SPtr _File;
    std::wstring _FileName;
    bool _UseSparseFile;
    KBlockFile::CreateOptions _Options;

    const std::uint32_t _AllocationTag;
};

//
// This is the async context for the KDiskBlockDevice::Mount() API.
//

class KDiskBlockDevice::MountContext final : public KAsyncContextBase
{
    friend void ::_delete<MountContext>(MountContext*);
    ~MountContext() override;

public:
    using SPtr = KSharedPtr<MountContext>;
    using CSPtr = KSharedPtr<MountContext const>;

    MountContext(
        /* [in] */ KDiskBlockDevice& BlockDevice
        );

    void
    StartMount(
        /* [in] */ bool CreateNew,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr
        );

private:
    void
    OnStart() override;

    void
    OnReuse() override;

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
};

//
// This is the async context for the KDiskBlockDevice::ReadNonContiguous() API
//
class KDiskBlockDevice::NonContiguousReadContext final : public KAsyncContextBase {
    public:
        using SPtr = KSharedPtr<NonContiguousReadContext>;
        using CSPtr = KSharedPtr<NonContiguousReadContext const>;

    private:
        friend void ::_delete<NonContiguousReadContext>(NonContiguousReadContext*);
        NonContiguousReadContext();
        ~NonContiguousReadContext() override;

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
    /* [in] */ bool UseSparseFile,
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
    ktl::DebugAssert([&] { return DeviceSize % KBlockDevice::_BlockSize == 0; });

    _Attributes.DeviceId = DeviceId;
    _Attributes.DeviceSize = DeviceSize;
    _Attributes.IsPersistent = true;
    _Attributes.IsWriteThrough = IsWriteThrough;

    _UseSparseFile = UseSparseFile;
    _Options = Options;

    _File = nullptr;

    try { _FileName.assign(FullyQualifiedDiskFileName); }
    catch (const std::bad_alloc&) { SetConstructorStatus(ktl::status::insufficient_resources); }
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
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync
    )

/*++

Routine Description:

    This routine 'mounts' the block device. If CreateNew is 'TRUE', it creates a file and sets the file size to the device size.
    Otherwise, it opens the existing file and sets the file size.

Arguments:

    CreateNew - Indicates if we want to create a new device, or open an existing one.

    Completion - Supplies the async completion callback delegate.

    ParentAsync - Supplies an optional parent async context.

Return Value:

    Appropriate error code or STATUS_PENDING.

--*/

{
    MountContext::SPtr async = new (_AllocationTag, GetThisAllocator()) MountContext(*this);
    if (!async)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode status = async->Status();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    async->StartMount(CreateNew, Completion, ParentAsync);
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
}

void
KDiskBlockDevice::MountContext::StartMount(
    /* [in] */ bool CreateNew,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync
    )

/*++

Routine Description:

    This routine starts mounting the block device.

Arguments:

    CreateNew - Indicates if we want to create a new device, or open an existing one.

    Completion - Supplies the async completion callback delegate.

    ParentAsync - Supplies an optional parent async context.

Return Value:

    None

--*/

{
    _CreateNew = CreateNew;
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
    ktl::DebugAssert([&] { return Parent == static_cast<KAsyncContextBase*>(this); });
#if !DBG
    static_cast<void>(Parent);
#endif

    ktl::StatusCode status = CompletingOperation.Status();
    if (!ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }

    ktl::DebugAssert([&] { return static_cast<bool>(_File); });

    if (!_CreateNew)
    {
        _BlockDevice->_File = _File;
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
    ktl::DebugAssert([&] { return Parent == static_cast<KAsyncContextBase*>(this); });
#if !DBG
    static_cast<void>(Parent);
#endif

    ktl::StatusCode status = CompletingOperation.Status();
    if (!ktl::status::succeeded(status))
    {
        ktl::DebugAssert([&] { return static_cast<bool>(_CreateNew); });
        CauseFileDeletion(status);
        return;
    }

    _BlockDevice->_File = _File;
    Complete(status);
}

void
KDiskBlockDevice::MountContext::CauseFileDeletion(ktl::StatusCode StatusToCompleteWith)
//  Continued from SetFileSizeCompletion() OR CreateFileCompletion()
{
    ktl::DebugAssert([&] { return !ktl::status::succeeded(StatusToCompleteWith); });
    ktl::DebugAssert([&] { return static_cast<bool>(_CreateNew); });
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

    ktl::ScopeExit resetOnFailure([&] {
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
    ktl::Invariant(_State == Initial, "_State == Initial");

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
                status = _BlockDevice->Read(offset, readSize, _IoBuffers[i], completion, this, _BlockDeviceReadOps[i]);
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

            status = _BlockDevice->Read(offset, lastReadSize, _IoBuffers[i], completion, this, _BlockDeviceReadOps[i]);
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
            ktl::Invariant(false, "false");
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


ktl::StatusCode
KDiskBlockDevice::AllocateFlushContext(
    /* [out] */ KAsyncContextBase::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    KBlockFile::FlushContext::SPtr context;
    auto status = _File->AllocateFlush(context, AllocationTag);
    Async = context.RawPtr();
    return status;
}

ktl::StatusCode
KDiskBlockDevice::AllocateTrimContext(
    /* [out] */ KAsyncContextBase::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
)
{
    KBlockFile::TrimContext::SPtr context;
    auto status = _File->AllocateTrim(context, AllocationTag);
    Async = context.RawPtr();
    return status;
}

ktl::StatusCode
KDiskBlockDevice::AllocateSetSystemIoPriorityHintContext(
    /* [out] */ KAsyncContextBase::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
)
{
    KBlockFile::SetSystemIoPriorityHintContext::SPtr context;
    auto status = _File->AllocateSetSystemIoPriorityHint(context, AllocationTag);
    Async = context.RawPtr();
    return status;
}

ktl::StatusCode
KDiskBlockDevice::AllocateQueryAllocationsContext(
    /* [out] */ KAsyncContextBase::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
)
{
    KBlockFile::QueryAllocationsContext::SPtr context;
    auto status = _File->AllocateQueryAllocations(context, AllocationTag);
    Async = context.RawPtr();
    return status;
}

ktl::StatusCode
KDiskBlockDevice::Flush(
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncContextBase::SPtr Async
    )
{
    return _File->Flush(Completion, ParentAsync, Async.DownCast<KBlockFile::FlushContext>());
}

ktl::StatusCode
KDiskBlockDevice::Trim(
    /* [in] */ std::uint64_t TrimFrom,
    /* [in] */ std::uint64_t TrimToPlusOne,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncContextBase::SPtr Async
)
{
    return _File->Trim(TrimFrom, TrimToPlusOne, Completion, ParentAsync, Async.DownCast<KBlockFile::TrimContext>());
}

ktl::StatusCode
KDiskBlockDevice::SetSystemIoPriorityHint(
    /* [in] */ KBlockFile::SystemIoPriorityHint Hint,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncContextBase::SPtr Async
)
{
    return _File->SetSystemIoPriorityHint(Hint, Completion, ParentAsync,
        Async.DownCast<KBlockFile::SetSystemIoPriorityHintContext>());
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
{
    return _File->QueryAllocations(QueryFrom, Length, Results, Completion, ParentAsync,
        Async.DownCast<KBlockFile::QueryAllocationsContext>());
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
    /* [in] */ bool UseSparseFile,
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

    UseSparseFile - if TRUE then underlying file is marked sparse

    CreateOptions - flags that affect how KBlockFile opens the underlying file

Return Value:

    Appropriate error code or STATUS_PENDING.

--*/

{
    DeviceObject = nullptr;

    KBlockDevice::SPtr deviceObject = new (AllocationTag, Allocator) KDiskBlockDevice(
        DeviceId,
        DeviceSize,
        IsWriteThrough,
        FullyQualifiedDiskFileName,
        UseSparseFile,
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
    return deviceObjectPtr->Mount(CreateNew, Completion, ParentAsync);
}

ktl::StatusCode
KDiskBlockDevice::AllocateReadContext(
    /* [out] */ KAsyncContextBase::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    KBlockFile::TransferContext::SPtr context;
    auto status = _File->AllocateTransfer(context, AllocationTag);
    Async = context.RawPtr();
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

    readContext = new (AllocationTag, GetThisAllocator()) NonContiguousReadContext();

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
KDiskBlockDevice::Read(
    /* [in] */ std::uint64_t Offset,
    /* [in] */ std::uint32_t Length,
    /* [out] */ KIoBuffer::SPtr& IoBuffer,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncContextBase::SPtr Async
    )

/*++

Routine Description:

    This routine reads a region of the block device to an IO_BUFFER. The IO_BUFFER is created by KDiskBlockDevice.
    Once its ref count drops to zero, it will release all its memory.

Arguments:

    Offset - Supplies the offset to read. It must be multiples of KBlockDevice::_BlockSize.

    Length - Supplies the length to read. It must be multiples of KBlockDevice::_BlockSize.

    IoBuffer - Returns the IO buffer that is read from the device.

    Completion - Supplies the async completion callback delegate.

    ParentAsync - Supplies an optional parent async context.

    Async - Supplies an optional async context that is allocated through KDiskBlockDevice::AllocateReadContext(),
        or reused from a previous context.

Return Value:

    Appropriate error code or STATUS_PENDING.

--*/

{
    ktl::StatusCode status;
    void* buffer;

    ktl::DebugAssert([&] { return Offset % KBlockDevice::_BlockSize == 0; });
    ktl::DebugAssert([&] { return Length % KBlockDevice::_BlockSize == 0; });

    if (Offset > _Attributes.DeviceSize || Length > _Attributes.DeviceSize - Offset)
    {
        return ktl::status::invalid_parameter;
    }

    #ifdef TRACE_BLOCK_DEVICE_IO
    KDbgPrintf("Device READ: Offset = %x, Length = %x\n", Offset, Length);
    #endif

    status = KIoBuffer::CreateSimple(Length, IoBuffer, buffer, GetThisAllocator());
    if (!ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, nullptr, 0, Length);
        IoBuffer = nullptr;
        return status;
    }

    return _File->Transfer(KBlockFile::eForeground, KBlockFile::eRead, Offset, buffer, Length,
        Completion, ParentAsync, Async.DownCast<KBlockFile::TransferContext>());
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

    BlockDeviceReadOps - Supplies an array of read contexts allocated through KBlockDevice::AllocateReadContext
        If present then the number of Ops in the array must be consistent with the ReadLength and BufferLength

Return Value:

    Appropriate error code or STATUS_PENDING.

--*/
{
    ktl::StatusCode status;

    ktl::DebugAssert([&] { return Offset % KBlockDevice::_BlockSize == 0; });
    ktl::DebugAssert([&] { return ReadLength % KBlockDevice::_BlockSize == 0; });
    ktl::DebugAssert([&] { return BufferLength % KBlockDevice::_BlockSize == 0; });

    if (ReadLength == 0 || BufferLength == 0 ||
        Offset > _Attributes.DeviceSize || ReadLength > _Attributes.DeviceSize - Offset)
    {
        return ktl::status::invalid_parameter;
    }

    #ifdef TRACE_BLOCK_DEVICE_IO
    KDbgPrintf("Device READNonContiguous: Offset = %x, Length = %x\n", Offset, ReadLength);
    #endif

    //
    // Ensure allocation of NonContiguousReadContext
    //
    KDiskBlockDevice::NonContiguousReadContext::SPtr readContext;
    readContext = down_cast<KDiskBlockDevice::NonContiguousReadContext, KAsyncContextBase>(Async);
    if (! readContext)
    {
        readContext = new (GetThisAllocationTag(), GetThisAllocator()) NonContiguousReadContext();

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

ktl::StatusCode
KDiskBlockDevice::AllocateWriteContext(
    /* [out] */ KAsyncContextBase::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    // KBlockFile uses the same transfer context for reads and writes.
    return AllocateReadContext(Async, AllocationTag);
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

    Async - Supplies an optional async context that is allocated through KDiskBlockDevice::AllocateWriteContext(),
        or reused from a previous context.

Return Value:

    Appropriate error code or STATUS_PENDING.

--*/

{
    #if DBG

    std::uint32_t length = IoBuffer.QuerySize();

    ktl::DebugAssert([&] { return Offset % KBlockDevice::_BlockSize == 0; });
    ktl::DebugAssert([&] { return length % KBlockDevice::_BlockSize == 0; });
    ktl::DebugAssert([&] { return Offset + length <= _Attributes.DeviceSize; });

    #ifdef TRACE_BLOCK_DEVICE_IO
    KDbgPrintf("Device WRITE: Offset = %x, Length = %x\n", Offset, length);
    #endif

    #endif

    return _File->Transfer(IoPriority, IoPriorityHint, KBlockFile::eWrite, Offset, IoBuffer,
        Completion, ParentAsync, Async.DownCast<KBlockFile::TransferContext>());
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
