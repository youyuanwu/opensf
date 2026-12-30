// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "data/utilities/UtilityBase.h"
#include "data/utilities/OperationData.h"
#include "data/utilities/StatusConverter.h"
#include "OperationDataStream.h"
#include "OperationDataStreamContext.h"

import std;

using namespace ktl;
using namespace TxnReplicator;
using namespace Data::Utilities;

class TxnReplicator::OperationDataStream::AsyncGetNextContextImpl
    : public AsyncGetNextContext
{
    friend OperationDataStream;
    K_FORCE_SHARED(AsyncGetNextContextImpl)

public:
    HRESULT StartGetNext(
        /* [in][optional] */ KAsyncContextBase * const parentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback callback) noexcept override;
    HRESULT GetResult(Data::Utilities::OperationData::CSPtr & result) noexcept override;

protected:
    void OnStart() noexcept override;

private:
    ktl::Task DoWork() noexcept;
    OperationDataStream::SPtr parent_;
    Data::Utilities::OperationData::CSPtr result_;
};

OperationDataStream::OperationDataStream()
    : KObject()
    , KShared()
    , IOperationDataStream()
{
}

OperationDataStream::~OperationDataStream()
{
}

void OperationDataStream::Dispose()
{
}

HRESULT OperationDataStream::CreateAsyncGetNextContext(/* [out] */ AsyncGetNextContext::SPtr & asyncContext) noexcept
{
    AsyncGetNextContextImpl::SPtr context = _new(OPERATIONDATASTREAM_TAG, GetThisAllocator()) AsyncGetNextContextImpl();
    if (!context)
    {
        return StatusConverter::ToHResult(STATUS_INSUFFICIENT_RESOURCES);
    }

    NTSTATUS status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return StatusConverter::ToHResult(status);
    }

    context->parent_ = this;

    asyncContext.Attach(context.DownCast<AsyncGetNextContext>());
    context.Detach();

    return S_OK;
}

//
// GetNext Operation
//
OperationDataStream::AsyncGetNextContextImpl::AsyncGetNextContextImpl()
    : parent_()
    , result_()
{
}

OperationDataStream::AsyncGetNextContextImpl::~AsyncGetNextContextImpl()
{
}

HRESULT OperationDataStream::AsyncGetNextContextImpl::StartGetNext(
    /* [in][optional] */ KAsyncContextBase * const parentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback callback) noexcept
{
    Start(parentAsyncContext, callback);

    return S_OK;
}

void OperationDataStream::AsyncGetNextContextImpl::OnStart() noexcept
{
    DoWork();
}

Task OperationDataStream::AsyncGetNextContextImpl::DoWork() noexcept
{
    KCoShared$ApiEntry();
    
    NTSTATUS status = co_await parent_->GetNextAsync(
        CancellationToken::None,
        result_);

    Complete(status);
}

HRESULT OperationDataStream::AsyncGetNextContextImpl::GetResult(OperationData::CSPtr & result) noexcept
{
    result = result_;
    return Result();
}
