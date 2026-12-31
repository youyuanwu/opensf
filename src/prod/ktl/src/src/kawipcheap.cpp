/*++

Module Name:

    KAWIpcHeap.cpp

Abstract:

    This file contains the implementation for the KAWIpc mechanism.
    This is a cross process IPC mechanism.

Author:

    Alan Warwick 05/2/2017

Environment:

    User mode

Notes:

Revision History:

--*/

#include <ktl.h>
#include <ktrace.h>
#include <kawipc.h>

import std;

std::uint32_t KAWIpcKIoBufferElement::GetSharedMemoryOffset()
{
    void* myPointer;
    std::uint32_t offset;

    myPointer = (void*)GetBuffer();
    offset = _Heap->GetSharedMemory()->PtrToOffset(myPointer);
    return(offset);
}

KAWIpcKIoBufferElement::KAWIpcKIoBufferElement()
{
    // Not used
    KInvariant(false);
}

KAWIpcKIoBufferElement::~KAWIpcKIoBufferElement()
{
    std::int32_t allocations;
    
    _Heap->Free(_Size, _Buffer);
    _Buffer = nullptr;
    
    allocations = --_Heap->_NumberAllocations;

    //
    // Release service activity taken when this KIoBufferElement was
    // created.
    //
    if (_ReleaseActivity)
    {
        _Heap->ReleaseServiceActivity();
    }
    
    _Heap = nullptr;
    
    _Size = 0;
}

void KAWIpcKIoBufferElement::OnDelete()
{
    KAWIpcPageAlignedHeap::SPtr heap = _Heap;
    
    this->~KAWIpcKIoBufferElement();

    //
    // Return element back to the free list
    //
    K_LOCK_BLOCK(heap->_Lock)
    {
        heap->_FreeIoBufferElements.InsertHead(this);      
    }    
}

KAWIpcKIoBufferElement::KAWIpcKIoBufferElement(
    /* [in] */ KAWIpcPageAlignedHeap& Heap,
    /* [in] */ void* Buffer,
    /* [in] */ std::uint32_t Size
    )
{    
    ktl::StatusCode status = ktl::status::success;
    
    _Heap = &Heap;

    ++_Heap->_NumberAllocations;
    
    //
    // KIoBufferElement fields
    //
    _FreeBuffer = false;
    _IsReference = false;
    _Buffer = Buffer;
    _Size = Size;
    _PageAccessChanged = false;
    
    //
    // Acquire a service activity on the parent heap which will be
    // released when this KIoBufferElement is destructed. This will
    // ensure that the heap will not close before all KIoBufferElements
    // are freed.
    //
    _ReleaseActivity = _Heap->TryAcquireServiceActivity();
    if (! _ReleaseActivity)
    {
        status = K_STATUS_API_CLOSED;
    }

    // NOTE: This routine should never return STATUS_NO_MORE_ENTRIES

    SetConstructorStatus(status); 
}

ktl::StatusCode KAWIpcKIoBufferElement::Create(
    /* [in] */ KAWIpcPageAlignedHeap& Heap,
    /* [in] */ void* Buffer,
    /* [in] */ std::uint32_t Size,
    /* [out] */ KIoBufferElement::SPtr& Context
)
{
    ktl::StatusCode status;
    KAWIpcKIoBufferElement* context = nullptr;
    KAWIpcPageAlignedHeap::SPtr heap = &Heap;

    K_LOCK_BLOCK(heap->_Lock)
    {
        context = heap->_FreeIoBufferElements.RemoveHead();
    }
    
    if (! context)
    {
        status = ktl::status::no_more_entries;
        KTraceFailedAsyncRequest(status, nullptr, Size, 0);

        //
        // There should always be enough preallocated for this to never
        // fail
        //
        KInvariant(false);
        return(status);
    }

    context = new((std::uint8_t*)(context)) KAWIpcKIoBufferElement(Heap, Buffer, Size);
    status = context->Status();

    if (! ktl::status::succeeded(status))
    {
        context->~KAWIpcKIoBufferElement();
        K_LOCK_BLOCK(heap->_Lock)
        {
            heap->_FreeIoBufferElements.InsertHead(context);      
        }
        
        KTraceFailedAsyncRequest(status, nullptr, Size, 0);
        return(status);
    }
    
    Context = context;
    return(status); 
}


KAWIpcPageAlignedHeap::KAWIpcPageAlignedHeap()
    : _FreeIoBufferElements(FIELD_OFFSET(KAWIpcKIoBufferElement, _FreeListEntry))
{
    // Not used
    KInvariant(false);
}

KAWIpcPageAlignedHeap::~KAWIpcPageAlignedHeap()
{
    KAWIpcKIoBufferElement* element;
    void* ptr;

    KInvariant(_FreeIoBufferElements.Count() == _NumberFreeElements);

    //
    // Empty and free the elements from the list
    //
    do
    {
        element = _FreeIoBufferElements.RemoveHead();
        if (element != nullptr)
        {
            ptr = (void*)element;
            _delete(ptr);
        }       
    } while (element != nullptr);
}

KAWIpcPageAlignedHeap::KAWIpcPageAlignedHeap(
    /* [in] */ KAWIpcSharedMemory& SharedMemory
    ) : _FreeIoBufferElements(FIELD_OFFSET(KAWIpcKIoBufferElement, _FreeListEntry))
{
    ktl::StatusCode status;

    _SharedMemory = &SharedMemory;

    //
    // Create the quota gate
    //
    status = KCoQuotaGate::Create(GetThisAllocationTag(), GetThisAllocator(), _QuotaGate);
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    //
    // Create an allocation bitmap for the allocator to use
    //
    std::uint32_t number4KBlocks = _SharedMemory->GetSize() / KAWIpcPageAlignedHeap::FourKB;
    status = KAllocationBitmap::Create(number4KBlocks, _Bitmap, GetThisAllocator(), GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    _Bitmap->SetAsFree(0, number4KBlocks);

    _MaximumAllocationPossible = _SharedMemory->GetSize();

    //
    // Create the list of preallocated KAWIpcKIoBufferElements
    //
    _NumberFreeElements = number4KBlocks;
    
    void* ptr;
    KAWIpcKIoBufferElement* element;
    for (std::uint32_t i = 0; i < number4KBlocks; i++)
    {
        ptr = (void*)_newArray<std::uint8_t>(GetThisAllocationTag(), GetThisAllocator(), sizeof(KAWIpcKIoBufferElement));
        if (ptr == nullptr)
        {
            SetConstructorStatus(ktl::status::insufficient_resources);
            return;
        }
        
        std::memset(ptr, 0, sizeof(KAWIpcKIoBufferElement));
        element =  (KAWIpcKIoBufferElement*)ptr;
        _FreeIoBufferElements.InsertHead(element);
    }
}

ktl::StatusCode KAWIpcPageAlignedHeap::Create(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ KAWIpcSharedMemory& SharedMemory,
    /* [out] */ KAWIpcPageAlignedHeap::SPtr& Context
)
{
    KAWIpcPageAlignedHeap::SPtr context;
    
    context = _new(AllocationTag, Allocator) KAWIpcPageAlignedHeap(SharedMemory);
    if (! context)
    {
        KTraceOutOfMemory(0, ktl::status::insufficient_resources, nullptr, 0, 0);
        return(ktl::status::insufficient_resources);
    }

    if (! ktl::status::succeeded(context->Status()))
    {
        return(context->Status());
    }

    Context = std::move(context);
    return(ktl::status::success);
}

ktl::Awaitable<ktl::StatusCode> KAWIpcPageAlignedHeap::OpenAsync(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride)
{
    ktl::StatusCode status;
    
    OpenAwaiter::SPtr awaiter;
    status = OpenAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *this, 
        awaiter,
        ParentAsync,
        GlobalContextOverride);

    if (!ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "OpenAwaiter::Create", status);
        co_return status;
    }

    co_return co_await *awaiter;
}

void KAWIpcPageAlignedHeap::OnServiceOpen()
{
    SetDeferredCloseBehavior();
    OpenTask();
}

Task KAWIpcPageAlignedHeap::OpenTask()
{
    ktl::StatusCode status = ktl::status::success;

    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcPageAlignedHeap::SPtr thisPtr = this;

    _NumberAllocations = 0;
    
    status = co_await _QuotaGate->ActivateAsync(_MaximumAllocationPossible);
    
    KDbgCheckpointWDataInformational(0,
                        "KAWIpcPageAlignedHeap::OpenTask", status,
                        (std::uint64_t)this,
                        0,
                        (std::uint64_t)0,
                        0); 

    CompleteOpen(status);
    
}

Task KAWIpcPageAlignedHeap::ShutdownQuotaGate()
{
    co_await _QuotaGate->DeactivateAsync();
}

ktl::Awaitable<ktl::StatusCode> KAWIpcPageAlignedHeap::CloseAsync()
{
    ktl::StatusCode status;

    CloseAwaiter::SPtr awaiter;
    status = CloseAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *this, 
        awaiter,
        nullptr,
        nullptr);

    if (!ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "CloseAwaiter::Create", status);
        co_return status;
    }
    
    co_return co_await *awaiter;
}

void KAWIpcPageAlignedHeap::OnDeferredClosing()
{
    ShutdownQuotaGate();
}

void KAWIpcPageAlignedHeap::OnServiceClose()
{
    CloseTask();
}

Task KAWIpcPageAlignedHeap::CloseTask()
{
    ktl::StatusCode status = ktl::status::success;

    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcPageAlignedHeap::SPtr thisPtr = this;
    
    KDbgCheckpointWDataInformational(0,
                        "KAWIpcPageAlignedHeap::CloseTask", status,
                        (std::uint64_t)this,
                        0,
                        0,
                        0);


    CompleteClose(status);
    co_return;
}


ktl::Awaitable<ktl::StatusCode> KAWIpcPageAlignedHeap::AllocateAsync(
    /* [in] */ std::uint32_t Size,
    /* [out] */ KIoBuffer::SPtr& IoBuffer
)
{
    KCoService$ApiEntry(true);
    
    ktl::StatusCode status;
    std::uint32_t remainingQuanta;

    if (((Size % KAWIpcPageAlignedHeap::FourKB) != 0) ||
        ((Size > GetMaximumAllocationPossible()) ||
         (Size == 0)))
    {
        status = ktl::status::invalid_buffer_size;
        KTraceFailedAsyncRequest(status, this, Size, GetMaximumAllocationPossible());
        co_return status; 
    }           

    status = co_await _QuotaGate->StartAcquireAsync(Size, nullptr);

    if (ktl::status::succeeded(status))
    {
        status = Allocate(Size, IoBuffer, remainingQuanta);
        if (! ktl::status::succeeded(status))
        {
            //
            // QuotaGate thinks we have enough space but Allocate
            // failed and this is not expected.
            //
            KInvariant(status == K_STATUS_API_CLOSED);
            KTraceFailedAsyncRequest(status, this, Size, GetMaximumAllocationPossible());
            _QuotaGate->ReleaseQuanta(remainingQuanta);
        }
    } else {
        KTraceFailedAsyncRequest(status, this, Size, GetMaximumAllocationPossible());
    }
    
    co_return status;       
}

ktl::StatusCode KAWIpcPageAlignedHeap::Allocate(
    /* [in] */ std::uint32_t Size,
    /* [out] */ KIoBuffer::SPtr& IoBuffer,
    /* [out] */ std::uint32_t& RemainingQuanta
)
{
    //
    // To keep things simple and the hopefully the heap from being too
    // fragmented, the allocation strategy relies upon the fact that a
    // KIoBuffer can be broken up into multiple discontiguous chunks.
    // Each allocation will be broken up into multiple 64K or 4K chunks
    //

    ktl::StatusCode status;
    bool b = true;
    void* startAddress;
    void* baseAddress;
    KIoBuffer::SPtr ioBuffer;
    KIoBufferElement::SPtr ioBufferElement;
    std::uint32_t number64K, number4K;
    std::uint32_t startBit = 0;

    KInvariant((Size % KAWIpcPageAlignedHeap::FourKB) == 0);
    
    RemainingQuanta = Size;
    
    if (Size > GetFreeAllocation())
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory(0, status, nullptr, 0, 0);        
        return(status);
    }
    
    number64K = Size / KAWIpcPageAlignedHeap::SixtyFourKB;
    number4K = (Size - (number64K * KAWIpcPageAlignedHeap::SixtyFourKB)) / KAWIpcPageAlignedHeap::FourKB;
    KInvariant( ((number64K * KAWIpcPageAlignedHeap::SixtyFourKB) + (number4K * KAWIpcPageAlignedHeap::FourKB)) == Size );

    status = KIoBuffer::CreateEmpty(ioBuffer, GetThisAllocator(), GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        KTraceOutOfMemory(0, status, nullptr, 0, 0);        
        return(status);
    }

    baseAddress = _SharedMemory->GetBaseAddress();
    for (std::uint32_t i = 0; i < number64K; i++)
    {
        K_LOCK_BLOCK(_Lock)
        {
            b = _Bitmap->Allocate(KAWIpcPageAlignedHeap::SixtyFourKBInBits, startBit);
        }
        if (! b)
        {
            //
            // There are not enough contiguous bits to satisfy the allocation, we
            // need to retry with 4K allocs. Any memory or bits
            // previously allocated will be freed as the
            // KAWIpcKIoBufferElement destructors run as a result of
            // freeing the KIoBuffer here.
            //
            ioBuffer = nullptr;
            status = ktl::status::insufficient_resources;
            KTraceFailedAsyncRequest(status, this, Size, KAWIpcPageAlignedHeap::SixtyFourKBInBits);

            //
            // Next Try to allocate all in 4K elements in case of fragmentation.
            //
            status = KIoBuffer::CreateEmpty(ioBuffer, GetThisAllocator(), GetThisAllocationTag());
            if (! ktl::status::succeeded(status))
            {
                KTraceOutOfMemory(0, status, nullptr, 0, 0);        
                return(status);
            }

            number4K =  Size / KAWIpcPageAlignedHeap::FourKB;
            break;
        }

        startAddress = (std::uint8_t*)baseAddress + (startBit * KAWIpcPageAlignedHeap::FourKB);
        status = KAWIpcKIoBufferElement::Create(*this,
                                                startAddress,
                                                KAWIpcPageAlignedHeap::SixtyFourKB,
                                                ioBufferElement);
        if (! ktl::status::succeeded(status))
        {
            if (status == ktl::status::no_more_entries)
            {
                //
                // Return bits back to bitmap only if memory allocation
                // failed
                //
                K_LOCK_BLOCK(_Lock)
                {
                    _Bitmap->Free(startBit, KAWIpcPageAlignedHeap::SixtyFourKBInBits);
                }
            } else {
                //
                // Otherwise the KAWIpcKIoBufferElement destructor has
                // been called and so the bits were freed and the
                // quanta returned
                //
                RemainingQuanta -= KAWIpcPageAlignedHeap::SixtyFourKB;
            }
            
            KTraceFailedAsyncRequest(status, this, Size, KAWIpcPageAlignedHeap::SixtyFourKBInBits);
            return(status);         
        }

        ioBuffer->AddIoBufferElement(*ioBufferElement);
    }

    for (std::uint32_t i = 0; i < number4K; i++)
    {
        K_LOCK_BLOCK(_Lock)
        {
            b = _Bitmap->Allocate(KAWIpcPageAlignedHeap::FourKBInBits, startBit);
        }
        if (! b)
        {
            //
            // There are not enough bits to satisfy the allocation, we
            // need to return out of memory. Any memory or bits
            // previously allocated will be freed as the
            // KAWIpcKIoBufferElement destructors run
            //
            status = ktl::status::insufficient_resources;
            KTraceFailedAsyncRequest(status, this, Size, KAWIpcPageAlignedHeap::FourKBInBits);
            return(status);
        }

        startAddress = (std::uint8_t*)baseAddress + (startBit * KAWIpcPageAlignedHeap::FourKB);
        status = KAWIpcKIoBufferElement::Create(*this,
                                                startAddress,
                                                KAWIpcPageAlignedHeap::FourKB,
                                                ioBufferElement);
        if (! ktl::status::succeeded(status))
        {
            if (status == ktl::status::no_more_entries)
            {
                //
                // Return bits back to bitmap only if memory allocation
                // failed
                //
                K_LOCK_BLOCK(_Lock)
                {
                    _Bitmap->Free(startBit, KAWIpcPageAlignedHeap::FourKBInBits);
                }
            } else {
                //
                // Otherwise the KAWIpcKIoBufferElement destructor has
                // been called and so the bits were freed and the
                // quanta returned
                //
                RemainingQuanta -= KAWIpcPageAlignedHeap::FourKB;
            }
            
            KTraceFailedAsyncRequest(status, this, Size, KAWIpcPageAlignedHeap::SixtyFourKBInBits);
            return(status);         
        }

        ioBuffer->AddIoBufferElement(*ioBufferElement);
    }
    
    IoBuffer = std::move(ioBuffer);
    return(ktl::status::success);
}


ktl::Awaitable<ktl::StatusCode> KAWIpcPageAlignedHeap::AllocateAsync(
    /* [in] */ std::uint32_t Size,
    /* [out] */ KIoBufferElement::SPtr& IoBufferElement
)
{
    KCoService$ApiEntry(true);
    
    ktl::StatusCode status;
    std::uint32_t remainingQuanta;

    if ( ((Size % KAWIpcPageAlignedHeap::FourKB) != 0) ||
         (Size > GetMaximumAllocationPossible()) ||
         (Size == 0))
    {
        status = ktl::status::invalid_buffer_size;
        KTraceFailedAsyncRequest(status, this, Size, GetMaximumAllocationPossible());
        co_return status; 
    }           

    status = co_await _QuotaGate->StartAcquireAsync(Size, nullptr);

    if (ktl::status::succeeded(status))
    {
        status = Allocate(Size, IoBufferElement, remainingQuanta);
        if (! ktl::status::succeeded(status))
        {
            //
            // QuotaGate thinks we have enough space but Allocate
            // failed and this is not expected.
            //
            KInvariant(status == K_STATUS_API_CLOSED);
            KTraceFailedAsyncRequest(status, this, Size, GetMaximumAllocationPossible());
            _QuotaGate->ReleaseQuanta(remainingQuanta);
        }
    } else {
        KTraceFailedAsyncRequest(status, this, Size, GetMaximumAllocationPossible());
    }
    
    co_return status;       
}

ktl::StatusCode KAWIpcPageAlignedHeap::Allocate(
    /* [in] */ std::uint32_t Size,
    /* [out] */ KIoBufferElement::SPtr& IoBufferElement,
    /* [out] */ std::uint32_t& RemainingQuanta
)
{
    ktl::StatusCode status;
    bool b = true;
    void* startAddress;
    void* baseAddress;
    KIoBufferElement::SPtr ioBufferElement;
    std::uint32_t startBit = 0;
    std::uint32_t number4K = Size / KAWIpcPageAlignedHeap::FourKB;

    KInvariant((Size % KAWIpcPageAlignedHeap::FourKB) == 0);
    
    RemainingQuanta = Size;
    
    if (Size > GetFreeAllocation())
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory(0, status, nullptr, 0, 0);        
        return(status);
    }
    
    baseAddress = _SharedMemory->GetBaseAddress();

    K_LOCK_BLOCK(_Lock)
    {
        b = _Bitmap->Allocate(number4K, startBit);
    }
    if (! b)
    {
        //
        // There are not enough contiguous bits to satisfy the
        // allocation.
        //
        // TODO: Can this occur when the heap is too fragmented ?
        //
        status = ktl::status::insufficient_resources;
        KTraceFailedAsyncRequest(status, this, Size, number4K);
        return(status);
    }

    startAddress = (std::uint8_t*)baseAddress + (startBit * KAWIpcPageAlignedHeap::FourKB);
    status = KAWIpcKIoBufferElement::Create(*this,
                                            startAddress,
                                            Size,
                                            ioBufferElement);
    if (! ktl::status::succeeded(status))
    {
        if (status == ktl::status::no_more_entries)
        {
            //
            // Return bits back to bitmap only if memory allocation
            // failed
            //
            K_LOCK_BLOCK(_Lock)
            {
                _Bitmap->Free(startBit, Size);
            }
        } else {
            //
            // Otherwise the KAWIpcKIoBufferElement destructor has
            // been called and so the bits were freed and the
            // quanta returned
            //
            RemainingQuanta -= Size;
        }

        KTraceFailedAsyncRequest(status, this, Size, Size);
        return(status);         
    }
    
    IoBufferElement = std::move(ioBufferElement);
    return(ktl::status::success);
}


void KAWIpcPageAlignedHeap::Free(
    /* [in] */ std::uint32_t Size,
    /* [in] */ void* AllocationPtr
  )
{
    std::uint32_t offset;
    void* baseAddress = _SharedMemory->GetBaseAddress();

    KInvariant((std::uintptr_t)(AllocationPtr) >= (std::uintptr_t)(baseAddress));

    //
    // Return bits back to the bitmap to indicate free memory
    //
    offset = (std::uint32_t)((std::uintptr_t)AllocationPtr - (std::uintptr_t)baseAddress);
    K_LOCK_BLOCK(_Lock)
    {
        _Bitmap->Free(offset / KAWIpcPageAlignedHeap::FourKB,
                      Size / KAWIpcPageAlignedHeap::FourKB);
    }

    _QuotaGate->ReleaseQuanta(Size);
}           

std::uint32_t KAWIpcPageAlignedHeap::GetFreeAllocation()
{
    std::uint32_t freeAllocation = 0;
    
    K_LOCK_BLOCK(_Lock)
    {
        freeAllocation = _Bitmap->QueryNumFreeBits() * FourKB;
    }
    return(freeAllocation);
};

