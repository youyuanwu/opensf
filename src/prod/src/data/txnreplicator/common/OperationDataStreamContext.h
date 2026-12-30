#pragma once

#include "IOperationDataStream.h"
#include "Common/ErrorCode.h"
#include "Common/HResultImports.h"
import opensf.win32.scalars;
#include <FabricAsyncContextBase.h>

namespace TxnReplicator
{
    class IOperationDataStream::AsyncGetNextContext
        : public Ktl::Com::FabricAsyncContextBase
    {
        K_FORCE_SHARED_WITH_INHERITANCE(AsyncGetNextContext)

    public:
        virtual HRESULT StartGetNext(
            KAsyncContextBase * const parentAsyncContext,
            KAsyncContextBase::CompletionCallback callback) noexcept = 0;

        virtual HRESULT GetResult(Data::Utilities::OperationData::CSPtr & result) noexcept = 0;
    };
}
