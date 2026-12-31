/*++

Module Name:

    kresourcelock.cpp

Abstract:

    This file contains the user mode and kernel mode implementations of a KResourceLock object.

Author:

    Norbert P. Kusters (norbertk) 18-Nov-2011

Environment:

    Kernel mode and User mode

Notes:

Revision History:

--*/

#include <ktl.h>
#include <ktrace.h>

import std;


KResourceLock::~KResourceLock(
    )
{
    KFatal(_SharedRefCount == 1);
    KFatal(!_ExclusiveAcquireInProgress);
    KFatal(!_ExclusiveWaiter);
    KFatal(!_Waiters.Count());
}

KResourceLock::KResourceLock(
    ) :
    _Waiters(FIELD_OFFSET(AcquireContext, ListEntry))
{
    _SharedRefCount = 1;
    _ExclusiveAcquireInProgress = false;
    _ExclusiveWaiter = NULL;
}

ktl::StatusCode
KResourceLock::Create(
    /* [out] */ KResourceLock::SPtr& ResourceLock,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    ktl::StatusCode status;

    ResourceLock = _new(AllocationTag, Allocator) KResourceLock;

    if (!ResourceLock) {
        return ktl::status::insufficient_resources;
    }

    status = ResourceLock->Status();

    if (!ktl::status::succeeded(status)) {
        ResourceLock = NULL;
        return status;
    }

    return ktl::status::success;
}

ktl::StatusCode
KResourceLock::AllocateAcquire(
    /* [out] */ AcquireContext::SPtr& Async,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    ktl::StatusCode status;

    Async = _new(AllocationTag, GetThisAllocator()) AcquireContext;

    if (!Async) {
        return ktl::status::insufficient_resources;
    }

    status = Async->Status();

    if (!ktl::status::succeeded(status)) {
        Async = NULL;
        return status;
    }

    return ktl::status::success;
}

void
KResourceLock::AcquireShared(
    /* [in] */ AcquireContext& Async,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync
    )

/*++

Routine Description:

    This routine does a shared acquire of this resource and completes once the resource is acquired.

Arguments:

    Async       - Supplies the context for this request.

    Completion  - Supplies the completion routine.

    ParentAsync - Supplies, optionally, a parent async to synchronize the completion with.

Return Value:

    None.

--*/

{
    if (Async.Status() != K_STATUS_NOT_STARTED) {
        Async.Reuse();
    }

    Async.InitializeForAcquire(*this, false);

    Async.Start(ParentAsync, Completion);
}

bool
KResourceLock::TryAcquireShared(
    )

/*++

Routine Description:

    This routine attempts a shared acquire of this resource and fails immediately if is not possible.

Arguments:

    None.

Return Value:

    FALSE   - The resource was not acquired.

    TRUE    - The resource was acquired.

--*/

{
    ++_SharedRefCount;

    if (_ExclusiveAcquireInProgress) {
        ReleaseShared();
        return false;
    }

    return true;
}

void
KResourceLock::AcquireExclusive(
    /* [in] */ AcquireContext& Async,
    /* [in] */ KAsyncContextBase::CompletionCallback Completion,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync
    )
{
    if (Async.Status() != K_STATUS_NOT_STARTED) {
        Async.Reuse();
    }

    Async.InitializeForAcquire(*this, true);

    Async.Start(ParentAsync, Completion);
}

void
KResourceLock::ReleaseShared(
    )
{
    std::int32_t r;

    r = --_SharedRefCount;
    KFatal(r >= 0);

    if (r) {
        return;
    }

    //
    // Check to see if this is the first touch to zero and complete the exclusive waiter in that case.
    //

    K_LOCK_BLOCK(_SpinLock)
    {
        if (_ExclusiveWaiter) {
            _ExclusiveWaiter->DoComplete(ktl::status::success);
            _ExclusiveWaiter = NULL;
        }
    }
}

void
KResourceLock::ReleaseExclusive(
    )
{
    bool exclusiveWaiterSet = false;
    AcquireContext* context;

    //
    // It must be the case that there isn't an exclusive waiter.  That is, the exclusive waiter has already received
    // notification that it has the lock.
    //

    K_LOCK_BLOCK(_SpinLock)
    {

        KFatal(!_ExclusiveWaiter);
        KFatal(_ExclusiveAcquireInProgress);

        context = _Waiters.RemoveHead();

        if (!context) {

            //
            // If there aren't any waiters, then just put this lock back into its initial state.
            //


            ++_SharedRefCount;
            _ExclusiveAcquireInProgress = false;

            return;
        }

        if (context->_IsExclusiveAcquire) {

            //
            // If the next waiter is exclusive, then keep the lock in the exclusive wait state and complete the next waiter.
            //

            context->DoComplete(ktl::status::success);

            return;
        }

        //
        // The next waiter is shared.  Grab all of the shared waiters and complete them.
        //

        ++_SharedRefCount;

        for (;;) {

            ++_SharedRefCount;

            context->DoComplete(ktl::status::success);

            context = _Waiters.RemoveHead();

            if (!context) {

                //
                // All of the waiters we're shared.  Allow new shared acquires to proceed from this point.
                //

                _ExclusiveAcquireInProgress = false;

                break;
            }

            if (context->_IsExclusiveAcquire) {

                //
                // Set up this exclusive waiter for the shared run down.
                //

                _ExclusiveWaiter = context;
                exclusiveWaiterSet = true;

                break;
            }
        }
    }

    //
    // Set up the exclusive waiter, if any, to be completed after the shared ref count goes to zero.
    //

    if (exclusiveWaiterSet) {
        ReleaseShared();
    }
}

KResourceLock::AcquireContext::~AcquireContext(
    )
{
    // Nothing.
}

KResourceLock::AcquireContext::AcquireContext(
    )
{
    // Nothing.
}

void
KResourceLock::AcquireContext::InitializeForAcquire(
    /* [in][out] */ KResourceLock& ResourceLock,
    /* [in] */ bool IsExclusiveAcquire
    )
{
    _ResourceLock = &ResourceLock;
    _IsExclusiveAcquire = IsExclusiveAcquire;
}

void
KResourceLock::AcquireContext::OnStart(
    )
{
    if (_IsExclusiveAcquire) {

        //
        // Exclusive acquire.
        //

        K_LOCK_BLOCK(_ResourceLock->_SpinLock)
        {
            if (_ResourceLock->_ExclusiveAcquireInProgress) {

                //
                // In this case there is already an exclusive owner of this lock.  Queue up to wait in line.
                //

                _ResourceLock->_Waiters.AppendTail(this);
                return;
            }

            //
            // It must be the case that there isn't an exclusive waiter since the above flag is not set.  Make this
            // context the exclusive waiter and initiate the shared rundown.
            //

            KFatal(_ResourceLock->_SharedRefCount);
            KFatal(!_ResourceLock->_ExclusiveWaiter);

            _ResourceLock->_ExclusiveAcquireInProgress = true;

            _ResourceLock->_ExclusiveWaiter = this;
        }

        //
        // Initiate the rundown for the exclusive acquire.
        //

        _ResourceLock->ReleaseShared();

        return;
    }

    //
    // Shared acquire.
    //

    K_LOCK_BLOCK(_ResourceLock->_SpinLock)
    {
        if (_ResourceLock->_ExclusiveAcquireInProgress) {

            //
            // The lock is being acquired exclusively.  Queue up to wait in line.
            //

            _ResourceLock->_Waiters.AppendTail(this);
            return;
        }

        //
        // All is clear.  Take a shared ref.
        //

        KFatal(_ResourceLock->_SharedRefCount);
        KFatal(!_ResourceLock->_ExclusiveWaiter);
        KFatal(!_ResourceLock->_Waiters.Count());

        ++_ResourceLock->_SharedRefCount;

        DoComplete(ktl::status::success);
    }
}

void
KResourceLock::AcquireContext::OnCancel(
    )
{
    bool b;

    K_LOCK_BLOCK(_ResourceLock->_SpinLock)
    {
        b = DoComplete(ktl::status::cancelled);

        if (!b) {

            //
            // The request has already been completed.
            //

            KTraceCancelCalled(this, false, false, 0);
            return;
        }

        KTraceCancelCalled(this, true, true, 0);

        //
        // Figure out what was just queued to complete, and dequeue it from the internal data structures.
        //

        if (this != _ResourceLock->_ExclusiveWaiter) {

            //
            // This is a queued request, not actively doing anything.  Just dequeue it.
            //

            _ResourceLock->_Waiters.Remove(this);

            return;
        }

        //
        // This is a cancel of an active exclusive acquire.  Execute the code as though there was a release.
        //

        _ResourceLock->_ExclusiveWaiter = NULL;
    }

    //
    // Do the release for the cancelled exclusive acquire.
    //

    _ResourceLock->ReleaseExclusive();
}

void
KResourceLock::AcquireContext::OnReuse(
    )
{
    _ResourceLock = NULL;
}

bool
KResourceLock::AcquireContext::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    return Complete(Status);
}
