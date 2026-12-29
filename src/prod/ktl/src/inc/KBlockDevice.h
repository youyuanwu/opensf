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
        const KGuid& DeviceId,
        std::uint64_t DeviceSize,
        std::uint8_t IsWriteThrough,
        std::uint8_t CreateNew,
        std::wstring_view FullyQualifiedDiskFileName,
        KBlockDevice::SPtr& DeviceObject,
        KAsyncContextBase::CompletionCallback Completion,
        KAsyncContextBase* const ParentAsync,
        KAllocator& Allocator,
        std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE,
        KReadCache* ReadCache = NULL,
        std::uint8_t NoCachingOnWrite = false,
        std::uint8_t UseSparseFile = false,
        std::uint32_t ReadAheadSize = 0,
        KBlockFile::CreateOptions = KBlockFile::CreateOptions::eNoIntermediateBuffering
        );


    static
    ktl::StatusCode
    CreateRamBlockDevice(
        const KGuid& DeviceId,
        std::uint64_t DeviceSize,
        KBlockDevice::SPtr& DeviceObject,
        KAsyncContextBase::CompletionCallback Completion,
        KAsyncContextBase* const ParentAsync,
        KAllocator& Allocator,
        std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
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
        std::uint8_t IsWriteThrough;

        //
        // Boolean flag to indicate if this device has a persistent storage.
        // If this flag is FALSE, data written to this device will be lost after crash or reboot.
        //
        std::uint8_t IsPersistent;

        //
        // Boolean flag to indicate if this device has a read cache enabled.
        //
        std::uint8_t IsReadCacheEnabled;

        //
        // Boolean flag to indicate if this device will cache writes into the read cache.
        //
        std::uint8_t NoCachingOnWrite;
    };

    virtual
    void
    QueryDeviceAttributes(
        DeviceAttributes& Attributes
        ) = 0;

    virtual
    void
    QueryDeviceHandle(
        void*& Handle
        ) = 0;

    virtual
    ktl::StatusCode
    AllocateReadContext(
        KAsyncContextBase::SPtr& Async,
        std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) = 0;

    virtual
    ktl::StatusCode
    AllocateNonContiguousReadContext(
        KAsyncContextBase::SPtr& Async,
        std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) = 0;

    virtual
    ktl::StatusCode
    AllocateWriteContext(
        KAsyncContextBase::SPtr& Async,
        std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) = 0;

    virtual
    ktl::StatusCode
    AllocateFlushContext(
        KAsyncContextBase::SPtr& Async,
        std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) = 0;

    virtual
    ktl::StatusCode
    AllocateTrimContext(
        KAsyncContextBase::SPtr& Async,
        std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) = 0;

    virtual
    ktl::StatusCode
    AllocateQueryAllocationsContext(
        KAsyncContextBase::SPtr& Async,
        std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) = 0;

    virtual
    ktl::StatusCode
    AllocateSetSystemIoPriorityHintContext(
        KAsyncContextBase::SPtr& Async,
        std::uint32_t AllocationTag = KTL_TAG_BLOCK_DEVICE
        ) = 0;	
	
    virtual
    ktl::StatusCode
    Read(
        std::uint64_t Offset,
        std::uint32_t Length,
        std::uint8_t ContiguousIoBuffer,
        KIoBuffer::SPtr& IoBuffer,
        KAsyncContextBase::CompletionCallback Completion,
        KAsyncContextBase* const ParentAsync = nullptr,
        KAsyncContextBase::SPtr Async = nullptr
        ) = 0;

    virtual
    ktl::StatusCode
    ReadNonContiguous(
        std::uint64_t Offset,
        std::uint32_t ReadLength,
        std::uint32_t BufferLength,
        KIoBuffer::SPtr& IoBuffer,
        KAsyncContextBase::CompletionCallback Completion,
        KAsyncContextBase* const ParentAsync = nullptr,
        KAsyncContextBase::SPtr Async = nullptr,
        KArray<KAsyncContextBase::SPtr>* const BlockDeviceReadOps = nullptr
        ) = 0;

    virtual
    ktl::StatusCode
    Write(
        std::uint64_t Offset,
        KIoBuffer& IoBuffer,
        KAsyncContextBase::CompletionCallback Completion,
        KAsyncContextBase* const ParentAsync = nullptr,
        KAsyncContextBase::SPtr Async = nullptr
        ) = 0;

    virtual
    ktl::StatusCode
    Write(
        KBlockFile::IoPriority IoPriority,
        std::uint64_t Offset,
        KIoBuffer& IoBuffer,
        KAsyncContextBase::CompletionCallback Completion,
        KAsyncContextBase* const ParentAsync = nullptr,
        KAsyncContextBase::SPtr Async = nullptr
        ) = 0;

    virtual
    ktl::StatusCode
    Write(
        KBlockFile::IoPriority IoPriority,
		KBlockFile::SystemIoPriorityHint IoPriorityHint,
        std::uint64_t Offset,
        KIoBuffer& IoBuffer,
        KAsyncContextBase::CompletionCallback Completion,
        KAsyncContextBase* const ParentAsync = nullptr,
        KAsyncContextBase::SPtr Async = nullptr
        ) = 0;

    virtual
    ktl::StatusCode
    Flush(
        KAsyncContextBase::CompletionCallback Completion,
        KAsyncContextBase* const ParentAsync = nullptr,
        KAsyncContextBase::SPtr Async = nullptr
        ) = 0;

    virtual
    ktl::StatusCode
    Trim(
        std::uint64_t TrimFrom,
        std::uint64_t TrimToPlusOne,
        KAsyncContextBase::CompletionCallback Completion,
        KAsyncContextBase* const ParentAsync = nullptr,
        KAsyncContextBase::SPtr Async = nullptr
        ) = 0;

    virtual
    ktl::StatusCode
    SetSystemIoPriorityHint(
        KBlockFile::SystemIoPriorityHint Hint,
        KAsyncContextBase::CompletionCallback Completion,
        KAsyncContextBase* const ParentAsync = nullptr,
        KAsyncContextBase::SPtr Async = nullptr
        ) = 0;

    virtual
    ktl::StatusCode
    QueryAllocations(
        std::uint64_t QueryFrom,
        std::uint64_t Length,
        std::vector<KBlockFile::AllocatedRange>& Results,
        KAsyncContextBase::CompletionCallback Completion,
        KAsyncContextBase* const ParentAsync = nullptr,
        KAsyncContextBase::SPtr Async = nullptr
        ) = 0;

	virtual
	ktl::StatusCode
	SetSparseFile(
		std::uint8_t IsSparseFile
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
