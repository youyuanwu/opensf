/*++

Module Name:

    KAWIpcRing.cpp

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


KAWIpcRing::KAWIpcRing()
{
    KInvariant(false);
}

KAWIpcRing::~KAWIpcRing()
{
    if (_IsCreator)
    {
        auto owner = std::atomic_ref(_Ring->Lock).load();
        KInvariant(owner == 0 || owner == _ClosedOwnerId);
        KInvariant(IsEmpty());
    }
}

KAWIpcRing::KAWIpcRing(
    /* [in] */ std::int32_t OwnerId,
    /* [in] */ KAWIpcSharedMemory& RingSharedMemory,
    /* [in] */ KAWIpcSharedMemory& MessageSharedMemory,
    /* [in] */ bool Initialize
    )
{
    _OwnerId = OwnerId;
    _RingSharedMemory = &RingSharedMemory;
    _MessageSharedMemory = &MessageSharedMemory;
    _IsCreator = Initialize;

    std::uint32_t ringOffset = 0;   // Ring header is always at the front
    _Ring = (RingHead*)_RingSharedMemory->OffsetToPtr(ringOffset);
    if (Initialize)
    {
        std::memset(_RingSharedMemory->GetBaseAddress(), 0, _RingSharedMemory->GetSize());
        std::uint32_t ringSize = ((_RingSharedMemory->GetSize() - FIELD_OFFSET(RingHead, Data)) / sizeof(std::uint32_t))-1;
        _Ring->PC.a.P = 0;
        _Ring->PC.a.C = ringSize;
        _Ring->Lock = 0;
        _Ring->NumberEntries = ringSize;
    }
    
    _NumberEntries = _Ring->NumberEntries;
}

ktl::StatusCode KAWIpcRing::CreateAndInitialize(
    /* [in] */ std::int32_t OwnerId,
    /* [in] */ KAWIpcSharedMemory& RingSharedMemory,
    /* [in] */ KAWIpcSharedMemory& MessageSharedMemory,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocatorTag,
    /* [out] */ KAWIpcRing::SPtr& Context
    )
{
    KAWIpcRing::SPtr context;
    
    context = _new(AllocatorTag, Allocator) KAWIpcRing(OwnerId, RingSharedMemory, MessageSharedMemory, true);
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

ktl::StatusCode KAWIpcRing::Create(
    /* [in] */ std::int32_t OwnerId,
    /* [in] */ KAWIpcSharedMemory& RingSharedMemory,
    /* [in] */ KAWIpcSharedMemory& MessageSharedMemory,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocatorTag,
    /* [out] */ KAWIpcRing::SPtr& Context
    )
{
    KAWIpcRing::SPtr context;
    
    context = _new(AllocatorTag, Allocator) KAWIpcRing(OwnerId, RingSharedMemory, MessageSharedMemory, false);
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

// STATUS_ARRAY_BOUNDS_EXCEEDED
// STATUS_IMPLEMENTATION_LIMIT
// STATUS_RING_NEWLY_EMPTY

ktl::StatusCode KAWIpcRing::Enqueue(
    /* [in] */ KAWIpcMessage* Message,
    /* [out] */ bool& WasEmpty
    )
{
    ktl::StatusCode status;
    std::uint32_t messageOffset;
    PANDC oldPC;
    std::uint32_t oldP;
    std::uint32_t newP;

    KInvariant(Message->Next == 0);

    if (IsLockedForClose())
    {
        return(ktl::status::file_forced_closed);
    }
        
    messageOffset = _MessageSharedMemory->PtrToOffset(Message);
    
    status = Lock();
    if (! ktl::status::succeeded(status))
    {
        // NOTE: Should only ever return here in unit test
        return(status);
    }
    KFinally([&](){ Unlock(); });
    
    oldPC.PAndC = _Ring->PC.PAndC;
    if (oldPC.a.P == oldPC.a.C)
    {
        return(ktl::status::array_bounds_exceeded);   // Full
    }

    // TODO: Consider usefulness of these error codes
    // STATUS_RING_PREVIOUSLY_EMPTY
    if ((IsEmpty(oldPC)) && (_Ring->WaitingForEvent == 1))
    {
        WasEmpty = true;
        _Ring->WaitingForEvent = 0;
    } else {
        WasEmpty = false;
    }

    Message->Next = 1;
    Message->OwnerId = _OwnerId;
    
    oldP = oldPC.a.P;
    newP = Advance(oldP);
	KInvariant(messageOffset != 1);
    _Ring->Data[oldP] = messageOffset;
    _Ring->PC.a.P = newP;

	KDbgCheckpointWDataInformational(0,
						"Enqueue", ktl::status::success,
						(std::uint64_t)this,
						(std::uint64_t)Message,
						(std::uint64_t)oldP,
						(std::uint64_t)_Ring->PC.PAndC);
	
    return(ktl::status::success);
}

ktl::StatusCode KAWIpcRing::Dequeue(
    /* [out] */ KAWIpcMessage*& Message
    )
{
    ktl::StatusCode status;
    std::uint32_t messageOffset;
    PANDC oldPC;
    std::uint32_t oldC;
    std::uint32_t newC;

    Message = nullptr;
    {        
        status = Lock();
        if (! ktl::status::succeeded(status))
        {
            return(status);
        }
        KFinally([&](){ Unlock(); });

        oldPC.PAndC = _Ring->PC.PAndC;

        if (IsEmpty(oldPC))
        {
            _Ring->WaitingForEvent = 1;
            return(ktl::status::not_found);
        }

        oldC = oldPC.a.C;
        newC = Advance(oldC);
        messageOffset = _Ring->Data[newC];
        _Ring->PC.a.C = newC;
    }
 
    Message = (KAWIpcMessage*)_MessageSharedMemory->OffsetToPtr(messageOffset);
    KInvariant(Message->Next == 1);
    Message->Next = 0;
    Message->OwnerId = 0;

	KDbgCheckpointWDataInformational(0,
						"Dequeue", ktl::status::success,
						(std::uint64_t)this,
						(std::uint64_t)Message,
						(std::uint64_t)newC,
						(std::uint64_t)_Ring->PC.PAndC);
	
	
    return(ktl::status::success);
}

ktl::StatusCode KAWIpcRing::LockForClose(
    )
{
    std::int32_t expected = 0;
    return std::atomic_ref(_Ring->LockedForClose).compare_exchange_strong(expected, _OwnerId)
        ? ktl::status::success : ktl::status::file_forced_closed;
}

ktl::StatusCode KAWIpcRing::LockInternal(
    /* [in] */ std::int32_t OwnerId
    )
{
    ktl::StatusCode status;
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::minutes(1);
    std::int32_t result;

    do
    {
        result = 0;
        if (!std::atomic_ref(_Ring->Lock).compare_exchange_strong(result, OwnerId))
        {
            if (std::chrono::steady_clock::now() > deadline)
            {
                //
                // If a lock cannot be acquired within a minute then
                // something is wrong and so we need to just failfast
                //
                status = ktl::status::invalid_lock_sequence;
                KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)this, (std::uint64_t)_Ring);
                KInvariant(false);
                return(status);
            }

            //
            // See if we can give the owner a chance to let go of the
            // lock
            //
            std::this_thread::yield();
        }
    } while (result != 0);
    
    return(ktl::status::success);
}


void KAWIpcRing::BreakOwner(
    /* [in] */ std::int32_t OwnerId
)
{
    if (std::atomic_ref(_Ring->Lock).compare_exchange_strong(OwnerId, 0))
    {
        KTraceFailedAsyncRequest(ktl::status::unsuccessful, nullptr, (std::uint64_t)this, (std::uint64_t)OwnerId);
    }
}
