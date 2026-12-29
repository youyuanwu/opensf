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
    std::int32_t OwnerId,
    KAWIpcSharedMemory& RingSharedMemory,
    KAWIpcSharedMemory& MessageSharedMemory,
    std::uint8_t Initialize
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

NTSTATUS KAWIpcRing::CreateAndInitialize(
    std::int32_t OwnerId,
    KAWIpcSharedMemory& RingSharedMemory,
    KAWIpcSharedMemory& MessageSharedMemory,
    KAllocator& Allocator,
    std::uint32_t AllocatorTag,
    KAWIpcRing::SPtr& Context
    )
{
    KAWIpcRing::SPtr context;
    
    context = _new(AllocatorTag, Allocator) KAWIpcRing(OwnerId, RingSharedMemory, MessageSharedMemory, true);
    if (! context)
    {
        KTraceOutOfMemory(0, STATUS_INSUFFICIENT_RESOURCES, nullptr, 0, 0);
        return(STATUS_INSUFFICIENT_RESOURCES);
    }

    if (! NT_SUCCESS(context->Status()))
    {
        return(context->Status());
    }

    Context = std::move(context);
    return(STATUS_SUCCESS); 
}

NTSTATUS KAWIpcRing::Create(
    std::int32_t OwnerId,
    KAWIpcSharedMemory& RingSharedMemory,
    KAWIpcSharedMemory& MessageSharedMemory,
    KAllocator& Allocator,
    std::uint32_t AllocatorTag,
    KAWIpcRing::SPtr& Context
    )
{
    KAWIpcRing::SPtr context;
    
    context = _new(AllocatorTag, Allocator) KAWIpcRing(OwnerId, RingSharedMemory, MessageSharedMemory, false);
    if (! context)
    {
        KTraceOutOfMemory(0, STATUS_INSUFFICIENT_RESOURCES, nullptr, 0, 0);
        return(STATUS_INSUFFICIENT_RESOURCES);
    }

    if (! NT_SUCCESS(context->Status()))
    {
        return(context->Status());
    }

    Context = std::move(context);
    return(STATUS_SUCCESS); 
}

// STATUS_ARRAY_BOUNDS_EXCEEDED
// STATUS_IMPLEMENTATION_LIMIT
// STATUS_RING_NEWLY_EMPTY

NTSTATUS KAWIpcRing::Enqueue(
    KAWIpcMessage* Message,
    std::uint8_t& WasEmpty
    )
{
    NTSTATUS status;
    std::uint32_t messageOffset;
    PANDC oldPC;
    std::uint32_t oldP;
    std::uint32_t newP;

    KInvariant(Message->Next == 0);

    if (IsLockedForClose())
    {
        return(STATUS_FILE_FORCED_CLOSED);
    }
        
    messageOffset = _MessageSharedMemory->PtrToOffset(Message);
    
    status = Lock();
    if (! NT_SUCCESS(status))
    {
        // NOTE: Should only ever return here in unit test
        return(status);
    }
    KFinally([&](){ Unlock(); });
    
    oldPC.PAndC = _Ring->PC.PAndC;
    if (oldPC.a.P == oldPC.a.C)
    {
        return(STATUS_ARRAY_BOUNDS_EXCEEDED);   // Full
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
						"Enqueue", STATUS_SUCCESS,
						(std::uint64_t)this,
						(std::uint64_t)Message,
						(std::uint64_t)oldP,
						(std::uint64_t)_Ring->PC.PAndC);
	
    return(STATUS_SUCCESS); 
}

NTSTATUS KAWIpcRing::Dequeue(
    KAWIpcMessage*& Message
    )
{
    NTSTATUS status;
    std::uint32_t messageOffset;
    PANDC oldPC;
    std::uint32_t oldC;
    std::uint32_t newC;

    Message = nullptr;
    {        
        status = Lock();
        if (! NT_SUCCESS(status))
        {
            return(status);
        }
        KFinally([&](){ Unlock(); });

        oldPC.PAndC = _Ring->PC.PAndC;

        if (IsEmpty(oldPC))
        {
            _Ring->WaitingForEvent = 1;
            return(STATUS_NOT_FOUND);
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
						"Dequeue", STATUS_SUCCESS,
						(std::uint64_t)this,
						(std::uint64_t)Message,
						(std::uint64_t)newC,
						(std::uint64_t)_Ring->PC.PAndC);
	
	
    return(STATUS_SUCCESS);
}

NTSTATUS KAWIpcRing::LockForClose(
    )
{
    std::int32_t expected = 0;
    return std::atomic_ref(_Ring->LockedForClose).compare_exchange_strong(expected, _OwnerId)
        ? STATUS_SUCCESS : STATUS_FILE_FORCED_CLOSED;
}

NTSTATUS KAWIpcRing::LockInternal(
    std::int32_t OwnerId
    )
{
    NTSTATUS status;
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
                status = STATUS_INVALID_LOCK_SEQUENCE;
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
    
    return(STATUS_SUCCESS);
}


void KAWIpcRing::BreakOwner(
    std::int32_t OwnerId
)
{
    if (std::atomic_ref(_Ring->Lock).compare_exchange_strong(OwnerId, 0))
    {
        KTraceFailedAsyncRequest(STATUS_UNSUCCESSFUL, nullptr, (std::uint64_t)this, (std::uint64_t)OwnerId);
    }
}
