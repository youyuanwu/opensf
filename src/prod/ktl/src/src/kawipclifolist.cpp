/*++

Module Name:

    KAWIpcLIFOList.cpp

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

#include <chrono>
#include <thread>
#include <ktl.h>
#include <ktrace.h>
#include <kawipc.h>


KAWIpcLIFOList::KAWIpcLIFOList()
{
}

KAWIpcLIFOList::~KAWIpcLIFOList()
{
    if (_IsCreator)
    {
        KInvariant(std::atomic_ref(*_OnListCountPtr).load() == (std::int32_t)((_Count64K + _Count4096 + _Count1024 + _Count64)));
    }
}

KAWIpcLIFOList::KAWIpcLIFOList(
    /* [in] */ KAWIpcSharedMemory& SharedMemory,
    /* [in] */ bool Initialize
    )
{   
    _SharedMemory = &SharedMemory;
    _IsCreator = Initialize;

    ListHeads* listHeads;
    listHeads = (ListHeads*)_SharedMemory->OffsetToPtr(0);
    
    if (Initialize)
    {
        //
        // Compute the number of messages for the different sizes
        //
        std::uint32_t totalSize;
        std::uint32_t sizeLeft;
        std::uint32_t count64K;
        std::uint32_t count4096;
        std::uint32_t count1024;
        std::uint32_t count64;
        std::uint32_t offset;
        KAWIpcMessage* message;
        std::memset(_SharedMemory->GetBaseAddress(), 0, _SharedMemory->GetSize());

        totalSize = _SharedMemory->GetSize();
        sizeLeft = totalSize - sizeof(ListHeads);
        
        if (sizeLeft > OneMb)
        {
            count64K = 4;
        } else {
            count64K = 2;
        }
        KAssert(sizeLeft >= (count64K * SixtyFourKb));
        sizeLeft -= count64K * SixtyFourKb;

        count4096 = (sizeLeft / 4) / FourKb;
        KAssert(sizeLeft >= (count4096 * FourKb));
        sizeLeft -= count4096 * FourKb;
                   
        count1024 = (sizeLeft / 2) / OneKb;
        KAssert(sizeLeft >= (count1024 * OneKb));
        sizeLeft -= count1024 * OneKb;
        
        KAssert(sizeLeft >= SixtyFour);
        count64 = sizeLeft / SixtyFour;

        //
        // Build lists of messages
        //
        offset = sizeof(ListHeads);

        _OnListCountPtr = &listHeads->OnListCount;
        *_OnListCountPtr = 0;
        
        listHeads->Offset64K = offset;
        _ListHead64K = &listHeads->Head64K.Head;
        _Count64K = count64K;
        for (std::uint32_t i = 0; i < count64K; i++)
        {
            message = (KAWIpcMessage*)_SharedMemory->OffsetToPtr(offset);
            message->SizeIncludingHeader = SixtyFourKb;
            Add(*message);
            offset += SixtyFourKb;
        }
        
        listHeads->Offset4096 = offset;
        _ListHead4096 = &listHeads->Head4096.Head;
        _Count4096 = count4096;
        for (std::uint32_t i = 0; i < count4096; i++)
        {
            message = (KAWIpcMessage*)_SharedMemory->OffsetToPtr(offset);
            message->SizeIncludingHeader = FourKb;
            Add(*message);
            offset += FourKb;
        }
                
        listHeads->Offset1024 = offset;
        _ListHead1024 = &listHeads->Head1024.Head;
        _Count1024 = count1024;
        for (std::uint32_t i = 0; i < count1024; i++)
        {
            message = (KAWIpcMessage*)_SharedMemory->OffsetToPtr(offset);
            message->SizeIncludingHeader = OneKb;
            Add(*message);
            offset += OneKb;
        }

        listHeads->Offset64 = offset;
        _ListHead64 = &listHeads->Head64.Head;
        _Count64 = count64;        
        for (std::uint32_t i = 0; i < count64; i++)
        {
            message = (KAWIpcMessage*)_SharedMemory->OffsetToPtr(offset);
            message->SizeIncludingHeader = SixtyFour;
            Add(*message);
            offset += SixtyFour;
        }               
    }
    else 
    {
        _ListHead64 = &listHeads->Head64.Head;
        _ListHead1024 = &listHeads->Head1024.Head;
        _ListHead4096 = &listHeads->Head4096.Head;
        _ListHead64K = &listHeads->Head64K.Head;
        _OnListCountPtr = &listHeads->OnListCount;
    }        
}

   
ktl::StatusCode KAWIpcLIFOList::CreateAndInitialize(
    /* [in] */ KAWIpcSharedMemory& SharedMemory,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocatorTag,
    /* [out] */ KAWIpcLIFOList::SPtr& Context
)
{
    KAWIpcLIFOList::SPtr context;
    
    context = _new(AllocatorTag, Allocator) KAWIpcLIFOList(SharedMemory, true);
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

ktl::StatusCode KAWIpcLIFOList::Create(
    /* [in] */ KAWIpcSharedMemory& SharedMemory,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocatorTag,
    /* [out] */ KAWIpcLIFOList::SPtr& Context
)
{
    KAWIpcLIFOList::SPtr context;
    
    context = _new(AllocatorTag, Allocator) KAWIpcLIFOList(SharedMemory, false);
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

KAWIpcMessage* KAWIpcLIFOList::Remove(
    /* [in] */ std::uint32_t Size
    )
{
    std::uint32_t* listHead = nullptr;
    std::uint32_t oldHead;
    std::uint32_t newHead;
    std::uint32_t entry;
    KAWIpcMessage* entryPtr;

    if (Size <= SixtyFour)
    {
        listHead = _ListHead64;
    } else if (Size <= OneKb) {
        listHead = _ListHead1024;       
    } else if (Size <= FourKb) {
        listHead = _ListHead4096;
    } else if (Size <= SixtyFourKb) {
        listHead = _ListHead64K;
    } else {
        KInvariant(false);    // Allocation greater than max
    }
    
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::minutes(1);

retry:  
    oldHead = std::atomic_ref(*listHead).load();
    if (oldHead == 0)
    {
        return nullptr;   // List empty
    }
    
    entry = oldHead;
    entryPtr = (KAWIpcMessage*)_SharedMemory->OffsetToPtr(entry);
    newHead = entryPtr->Next;
    
    if (!std::atomic_ref(*listHead).compare_exchange_strong(oldHead, newHead))
    {
        if (std::chrono::steady_clock::now() > deadline)
        {
            //
            // If a lock cannot be acquired within a minute then
            // something is wrong and so we need to just failfast
            //
            KTraceFailedAsyncRequest(ktl::status::unsuccessful, nullptr, (std::uint64_t)this, (std::uint64_t)listHead);
            KInvariant(false);
        }
        
        std::this_thread::yield();
        goto retry;
    }
    entryPtr->Next = 0;
    --std::atomic_ref(*_OnListCountPtr);
    
    return(entryPtr);
}

void KAWIpcLIFOList::Add(
    /* [in] */ KAWIpcMessage& Message
    )
{
    std::uint32_t* listHead = nullptr;
    std::uint32_t oldHead;
    std::uint32_t newHead;
    std::uint32_t size;
    std::uint32_t entryOffset;
    KAWIpcMessage* message = &Message;

    KInvariant(message->Next == 0);
    
    size = message->SizeIncludingHeader;

    switch(size)
    {
        case SixtyFour:
        {
            listHead = _ListHead64;
            break;
        }
        
        case OneKb:
        {
            listHead = _ListHead1024;
            break;
        }
        
        case FourKb:
        {
            listHead = _ListHead4096;
            break;
        }
        
        case SixtyFourKb:
        {
            listHead = _ListHead64K;
            break;
        }
        
        default:
        {
            KInvariant(false);
        }
    }
        
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::minutes(1);

retry:
    entryOffset =_SharedMemory->PtrToOffset(message);
    oldHead = std::atomic_ref(*listHead).load();
    message->Next = oldHead;
    newHead = entryOffset;
    if (!std::atomic_ref(*listHead).compare_exchange_strong(oldHead, newHead))
    {
        if (std::chrono::steady_clock::now() > deadline)
        {
            //
            // If a lock cannot be acquired within a minute then
            // something is wrong and so we need to just failfast
            //
            KTraceFailedAsyncRequest(ktl::status::unsuccessful, nullptr, (std::uint64_t)this, (std::uint64_t)listHead);
            KInvariant(false);
        }
        
        std::this_thread::yield();
        goto retry;
    }
    ++std::atomic_ref(*_OnListCountPtr);
}


KAWIpcMessageAllocator::KAWIpcMessageAllocator()
{
}

KAWIpcMessageAllocator::~KAWIpcMessageAllocator()
{
}

ktl::StatusCode KAWIpcMessageAllocator::Create(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocatorTag,
    /* [out] */ KAWIpcMessageAllocator::SPtr& Context
    )
{
    KAWIpcMessageAllocator::SPtr context;
    
    context = _new(AllocatorTag, Allocator) KAWIpcMessageAllocator();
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

ktl::Awaitable<ktl::StatusCode> KAWIpcMessageAllocator::OpenAsync(
    /* [in] */ KAWIpcLIFOList& Lifo,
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

    _Lifo = &Lifo;

    co_return co_await *awaiter;
}

void KAWIpcMessageAllocator::OnServiceOpen()
{
    SetDeferredCloseBehavior();
    OpenTask();
}

Task KAWIpcMessageAllocator::OpenTask()
{
    ktl::StatusCode status = ktl::status::success;

    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcMessageAllocator::SPtr thisPtr = this;

    _IsCancelled = false;
    
    KDbgCheckpointWDataInformational(0,
                        "KAWIpcMessageAllocator::OpenTask", status,
                        (std::uint64_t)this,
                        (std::uint64_t)_Lifo.RawPtr(),
                        (std::uint64_t)0,
                        (std::uint64_t)0);

    CompleteOpen(status);   
    co_return;
}

ktl::Awaitable<ktl::StatusCode> KAWIpcMessageAllocator::CloseAsync()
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

void KAWIpcMessageAllocator::OnDeferredClosing()
{
    //
    // Cancel any waiting operations
    //
    _IsCancelled = true;
}

void KAWIpcMessageAllocator::OnServiceClose()
{
    CloseTask();
}

Task KAWIpcMessageAllocator::CloseTask()
{
    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcMessageAllocator::SPtr thisPtr = this;
    
    KDbgCheckpointWDataInformational(0,
                        "KAWIpcMessageAllocator::CloseTask", ktl::status::success,
                        (std::uint64_t)this,
                        (std::uint64_t)_Lifo.RawPtr(),
                        (std::uint64_t)0,
                        (std::uint64_t)0);
    
    CompleteClose(ktl::status::success);
    co_return;
}

ktl::Awaitable<ktl::StatusCode> KAWIpcMessageAllocator::AllocateAsync(
    /* [in] */ std::uint32_t Size,
    /* [out] */ KAWIpcMessage*& Message
    )
{
    KCoService$ApiEntry(true);

    KAWIpcMessageAllocator::SPtr thisPtr = this;
    static const std::uint32_t startThrottleDelayInMs = 1;
    static const std::uint32_t maxThrottleDelayInMs = 256;
    std::uint32_t throttleDelayInMs = startThrottleDelayInMs;
    ktl::StatusCode status = ktl::status::success;
    ktl::StatusCode statusDontCare;
        
    Message = nullptr;
    do
    {
        Message = _Lifo->Remove(Size);
        if (Message == nullptr)
        {
            //
            // Free list is empty so we need to first check if the LIFO is
            // shutting down and wait for messages to be
            // freed. We do not have a notification for this; Consider adding
            // one. For now, just wait a ms and try again. Note that
            // this is a natural throttle point
            //
            if (_IsCancelled)
            {
                status = ktl::status::cancelled;
                break;
            }

            statusDontCare = co_await KTimer::StartTimerAsync(GetThisAllocator(), KTL_TAG_TEST, throttleDelayInMs, nullptr, nullptr);
            throttleDelayInMs = throttleDelayInMs * 2;
            if (throttleDelayInMs > maxThrottleDelayInMs)
            {
                throttleDelayInMs = maxThrottleDelayInMs;
            }
        }       
    } while (Message == nullptr);
    
    co_return(status);
}

void KAWIpcMessageAllocator::Free(
    /* [in] */ KAWIpcMessage* Message
    )
{
    _Lifo->Add(*Message);
}