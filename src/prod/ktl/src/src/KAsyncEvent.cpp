/*++

    (c) 2011 by Microsoft Corp. All Rights Reserved.

    KAsyncEvent.cpp

    Description:
      Kernel Template Library (KTL): Async Event Implementation

    History:
      richhas          15-Apr-2010         Initial version.

--*/

#include "ktl.h"

//** KAsyncEvent implementation
KAsyncEvent::KAsyncEvent(std::uint8_t IsManualReset, std::uint8_t InitialState)
    :   _IsManualReset(IsManualReset),
        _IsSignaled(InitialState),
        _Waiters(FIELD_OFFSET(WaitContext, _Links))
{
}

KAsyncEvent::~KAsyncEvent()
{
    KFatal(_Waiters.Count() == 0);
}

void
KAsyncEvent::SetEvent()
{
    WaitContext* waiter = nullptr;

    K_LOCK_BLOCK(_ThisLock)
    {
        if (!_IsSignaled)
        {
            if (_IsManualReset)
            {
                // BUG, richhas, xxxxx, Consider adding a primitive to KNodeList to allow moving the entire contents of
                //                      one list to another VERY QUICKLY
                _IsSignaled = true;
                while (_Waiters.Count() > 0)
                {
                    WaitContext* nextWaiter = _Waiters.RemoveHead();
                    nextWaiter->Complete(STATUS_SUCCESS);
                }
            }
            else    // Auto Reset mode
            {
                waiter = _Waiters.RemoveHead();
                _IsSignaled = (waiter == nullptr);  // Leave in the signaled state if no pending waiters
            }
        }
    }

    if (waiter != nullptr)
    {
        // Let first waiter go
        waiter->Complete(STATUS_SUCCESS);
    }
}

void
KAsyncEvent::ResetEvent()
{
    K_LOCK_BLOCK(_ThisLock)
    {
        _IsSignaled = false;
    }
}

std::uint8_t
KAsyncEvent::IsSignaled() const
{
    return _IsSignaled;
}

std::uint8_t
KAsyncEvent::IsManualResetMode()
{
    return _IsManualReset;
}

std::uint32_t
KAsyncEvent::CountOfWaiters()
{
    std::uint32_t       result = 0;
    K_LOCK_BLOCK(_ThisLock)
    {
        result = _Waiters.Count();
    }
    return result;
}

void
KAsyncEvent::Wait(WaitContext* const NewWaiter)
{
    KAssert((NewWaiter->_Links.Blink == nullptr) && (NewWaiter->_Links.Flink == nullptr));  // Not on a list
    std::uint8_t completeNewWaiter = false;

    K_LOCK_BLOCK(_ThisLock)
    {
        if ((completeNewWaiter = _IsSignaled) == true)
        {
            if (!_IsManualReset)
            {
                // Auto-reset
                _IsSignaled = false;
            }
        }
        else
        {
            // Must suspend NewWaiter
            _Waiters.AppendTail(NewWaiter);
        }
    }

    if (completeNewWaiter)
    {
        NewWaiter->Complete(STATUS_SUCCESS);
    }
}

void
KAsyncEvent::CancelWait(WaitContext* const Waiter)
{
    WaitContext* waiterRemoved = nullptr;

    K_LOCK_BLOCK(_ThisLock)
    {
        waiterRemoved = _Waiters.Remove(Waiter);
    }

    if (waiterRemoved != nullptr)
    {
        KAssert(Waiter == waiterRemoved);
        std::uint8_t completeAccepted =  Waiter->Complete(STATUS_CANCELLED);
        KFatal(completeAccepted);
    }
}

void
KAsyncEvent::ChangeMode(std::uint8_t IsManualReset)
{
    K_LOCK_BLOCK(_ThisLock)
    {
        _IsManualReset = IsManualReset;
    }
}

NTSTATUS
KAsyncEvent::CreateWaitContext(
    std::uint32_t AllocationTag,
    KAllocator& Allocator,
    WaitContext::SPtr& Context)
{
    Context = _new(AllocationTag, Allocator) WaitContext(this);
    if (!Context)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    NTSTATUS status = Context->Status();
    if (!NT_SUCCESS(status))
    {
        Context.Reset();
    }

    return status;
}

KAsyncEvent::WaitContext::WaitContext(KAsyncEvent* const Owner)
    :   _OwningAsyncEvent(Owner)
{
}

KAsyncEvent::WaitContext::~WaitContext()
{
}

void
KAsyncEvent::WaitContext::StartWaitUntilSet(
    KAsyncContextBase* const ParentAsyncContext,
    KAsyncContextBase::CompletionCallback CallbackPtr)
{
    Start(ParentAsyncContext, CallbackPtr);
}

void
KAsyncEvent::WaitContext::OnStart()
{
    _OwningAsyncEvent->Wait(this);
}

void
KAsyncEvent::WaitContext::OnCancel()
{
    _OwningAsyncEvent->CancelWait(this);
}

void
KAsyncEvent::WaitContext::OnReuse()
{
    KAssert((_Links.Blink == nullptr) && (_Links.Flink == nullptr));  // Not on a list
}

