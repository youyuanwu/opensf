/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    KBlockDevice.h

Abstract:

    This file defines a block device abstraction. 
    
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

#pragma once

const std::uint32_t KTL_TAG_BLOCK_DEVICE = 'klBK';      // 'KBlk' Default TAG for KBlockDevice allocations.

class KBlockDevice : public KObject<KBlockDevice>, public KShared<KBlockDevice>
{
    K_FORCE_SHARED_WITH_INHERITANCE(KBlockDevice);
public:
    static const std::uint32_t _BlockSize = 0x1000;     // 4 KB

    static
    ktl::StatusCode
    CreateDiskBlockDevice(
        /* [in] */ const KGuid& DeviceId,
        /* [in] */ std::uint64_t DeviceSize,
        /* [in] */ bool IsWriteThrough,
        /* [in] */ bool CreateNew,
        /* [in] */ std::wstring_view FullyQualifiedDiskFileName,
        /* [out] */ KBlockDevice::SPtr& DeviceObject,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync,
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE,
        /* [in][optional] */ KReadCache* ReadCache = NULL,
        /* [in] */ bool NoCachingOnWrite = false,
        /* [in] */ bool UseSparseFile = false,
        /* [in] */ std::uint32_t ReadAheadSize = 0,
        /* [in] */ KBlockFile::CreateOptions = KBlockFile::CreateOptions::eNoIntermediateBuffering
        );


    static
    ktl::StatusCode
    CreateRamBlockDevice(
        /* [in] */ const KGuid& DeviceId,
        /* [in] */ std::uint64_t DeviceSize,
        /* [out] */ KBlockDevice::SPtr& DeviceObject,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync,
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        );

    struct DeviceAttributes
    {
        //
        // Unique ID of this block device.
        // It is a logic ID and can be used to differentiate different KBlockDevice objects.
        // This ID may or may not be related to any physical volume and disk ID.
        //
        KGuid DeviceId;

        //
        // Size of the block device in bytes. It must be multiples of KBlockDevice::_BlockSize.
        //
        std::uint64_t DeviceSize;

        //
        // Boolean flag to indicate if writes to this device are write-through.
        //
        bool IsWriteThrough;

        //
        // Boolean flag to indicate if this device has a persistent storage.
        // If this flag is FALSE, data written to this device will be lost after crash or reboot.
        //
        bool IsPersistent;

        //
        // Boolean flag to indicate if this device has a read cache enabled.
        //
        bool IsReadCacheEnabled;

        //
        // Boolean flag to indicate if this device will cache writes into the read cache.
        //
        bool NoCachingOnWrite;
    };

    virtual
    void
    QueryDeviceAttributes(
        /* [out] */ DeviceAttributes& Attributes
        ) = 0;

    virtual
    void
    QueryDeviceHandle(
        /* [out] */ void*& Handle
        ) = 0;

    virtual
    ktl::StatusCode
    AllocateReadContext(
        /* [out] */ KAsyncContextBase::SPtr& Async,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) = 0;

    virtual
    ktl::StatusCode
    AllocateNonContiguousReadContext(
        /* [out] */ KAsyncContextBase::SPtr& Async,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) = 0;

    virtual
    ktl::StatusCode
    AllocateWriteContext(
        /* [out] */ KAsyncContextBase::SPtr& Async,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) = 0;

    virtual
    ktl::StatusCode
    AllocateFlushContext(
        /* [out] */ KAsyncContextBase::SPtr& Async,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) = 0;

    virtual
    ktl::StatusCode
    AllocateTrimContext(
        /* [out] */ KAsyncContextBase::SPtr& Async,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) = 0;

    virtual
    ktl::StatusCode
    AllocateQueryAllocationsContext(
        /* [out] */ KAsyncContextBase::SPtr& Async,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) = 0;

    virtual
    ktl::StatusCode
    AllocateSetSystemIoPriorityHintContext(
        /* [out] */ KAsyncContextBase::SPtr& Async,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) = 0;	
	
    virtual
    ktl::StatusCode
    Read(
        /* [in] */ std::uint64_t Offset,
        /* [in] */ std::uint32_t Length,
        /* [in] */ bool ContiguousIoBuffer,
        /* [out] */ KIoBuffer::SPtr& IoBuffer,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
        /* [in][optional] */ KAsyncContextBase::SPtr Async = nullptr
        ) = 0;

    virtual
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
        ) = 0;

    virtual
    ktl::StatusCode
    Write(
        /* [in] */ std::uint64_t Offset,
        /* [in] */ KIoBuffer& IoBuffer,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
        /* [in][optional] */ KAsyncContextBase::SPtr Async = nullptr
        ) = 0;

    virtual
    ktl::StatusCode
    Write(
        /* [in] */ KBlockFile::IoPriority IoPriority,
        /* [in] */ std::uint64_t Offset,
        /* [in] */ KIoBuffer& IoBuffer,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
        /* [in][optional] */ KAsyncContextBase::SPtr Async = nullptr
        ) = 0;

    virtual
    ktl::StatusCode
    Write(
        /* [in] */ KBlockFile::IoPriority IoPriority,
		/* [in] */ KBlockFile::SystemIoPriorityHint IoPriorityHint,
        /* [in] */ std::uint64_t Offset,
        /* [in] */ KIoBuffer& IoBuffer,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
        /* [in][optional] */ KAsyncContextBase::SPtr Async = nullptr
        ) = 0;

    virtual
    ktl::StatusCode
    Flush(
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
        /* [in][optional] */ KAsyncContextBase::SPtr Async = nullptr
        ) = 0;

    virtual
    ktl::StatusCode
    Trim(
        /* [in] */ std::uint64_t TrimFrom,
        /* [in] */ std::uint64_t TrimToPlusOne,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
        /* [in][optional] */ KAsyncContextBase::SPtr Async = nullptr
        ) = 0;

    virtual
    ktl::StatusCode
    SetSystemIoPriorityHint(
        /* [in] */ KBlockFile::SystemIoPriorityHint Hint,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
        /* [in][optional] */ KAsyncContextBase::SPtr Async = nullptr
        ) = 0;

    virtual
    ktl::StatusCode
    QueryAllocations(
        /* [in] */ std::uint64_t QueryFrom,
        /* [in] */ std::uint64_t Length,
        /* [in][out] */ std::vector<KBlockFile::AllocatedRange>& Results,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion,
        /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
        /* [in][optional] */ KAsyncContextBase::SPtr Async = nullptr
        ) = 0;

	virtual
	ktl::StatusCode
	SetSparseFile(
		/* [in] */ bool IsSparseFile
		) = 0;

    virtual
    void
    Close(
        ) = 0;
};

//
// Implementation of the base class ctor and dtor.
//

inline
KBlockDevice::KBlockDevice()
{
}

inline
KBlockDevice::~KBlockDevice()
{
}
