/*++

    (c) 2012 by Microsoft Corp. All Rights Reserved.

    KDomPipe.cpp

    Description:
      KTL Document Object Model pipe

    History:
      richhas          05-Mar-2012         Initial version.

--*/

#include <KDomPipe.h>

import std;

//*** KDomPipeQueuedWriteOp implementation
KDomPipeQueuedWriteOp::KDomPipeQueuedWriteOp()
{
}

KDomPipeQueuedWriteOp::~KDomPipeQueuedWriteOp()
{
    KAssert(_Dom == nullptr);
}

void KDomPipeQueuedWriteOp::OnStart()
{
}


//*** KDomPipe implementation
KDomPipe::KDomPipe()
    :   KAsyncQueue<KDomPipeQueuedWriteOp>(KTL_TAG_DOM, FIELD_OFFSET(KDomPipeQueuedWriteOp, _QueueEntry))
{
}

KDomPipe::~KDomPipe()
{
}

ktl::StatusCode
KDomPipe::Create(/* [out] */ KDomPipe::SPtr& Result, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag)
{
    ktl::StatusCode        status;

    Result = _new(AllocationTag, Allocator) KDomPipe();
    if (Result == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    status = Result->Status();
    if (!ktl::status::succeeded(status))
    {
        Result = nullptr;
    }

    return status;
}

ktl::StatusCode
KDomPipe::StartWrite(
    /* [in] */ KIDomNode& Dom,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ CompletionCallback CallbackPtr)
{
    ktl::StatusCode        status;
    KDomPipeQueuedWriteOp::SPtr op = _new(KTL_TAG_DOM, GetThisAllocator()) KDomPipeQueuedWriteOp();
    if (op == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    op->_Dom = &Dom;
    op->Start(ParentAsyncContext, CallbackPtr);
    status = __super::Enqueue(*op);
    if (!ktl::status::succeeded(status))
    {
        op->_Dom = nullptr;
        op->Complete(status);
    }

    return ktl::status::pending;
}

//*** KDomPipe::DequeueOperation implementation
ktl::StatusCode
KDomPipe::CreateDequeueOperation(/* [out] */ KDomPipe::DequeueOperation::SPtr& Result)
{
    ktl::StatusCode status = ktl::status::success;

    Result = _new(_AllocationTag, GetThisAllocator()) KDomPipe::DequeueOperation(*this, _ThisVersion);
    if (Result == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    status = Result->Status();
    if (!ktl::status::succeeded(status))
    {
        Result.Reset();
    }

    return status;
}

KDomPipe::DequeueOperation::DequeueOperation(KDomPipe& Owner, std::uint32_t const OwnerVersion)
    :   KAsyncQueue<KDomPipeQueuedWriteOp>::DequeueOperation(Owner, OwnerVersion)
{
}

KDomPipe::DequeueOperation::~DequeueOperation()
{
}

void    /* override */
KDomPipe::DequeueOperation::CompleteDequeue(KDomPipeQueuedWriteOp& ItemDequeued)
{
    _Dom = std::move(ItemDequeued._Dom);
    KFatal(ItemDequeued.Complete(ktl::status::success));
    __super::CompleteDequeue(ItemDequeued);
}

void 
KDomPipe::DequeueOperation::OnReuse()
{
    _Dom = nullptr;
    __super::OnReuse();
}
