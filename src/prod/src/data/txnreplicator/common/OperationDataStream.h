// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "IOperationDataStream.h"

namespace TxnReplicator
{
    //
    // Implements IOperationDataStream and additionally provides a helper method to convert the ktl async to ktl awaitable
    //
    class OperationDataStream
        : public KObject<OperationDataStream>
        , public KShared<OperationDataStream>
        , public IOperationDataStream
    {
        K_FORCE_SHARED_WITH_INHERITANCE(OperationDataStream)
        K_SHARED_INTERFACE_IMP(IOperationDataStream)
        K_SHARED_INTERFACE_IMP(IDisposable)

    public:

        Common::SfResult CreateAsyncGetNextContext(/* [out] */ KSharedPtr<AsyncGetNextContext> & asyncContext) noexcept override;

        virtual ktl::Awaitable<ktl::StatusCode> GetNextAsync(
            /* [in] */ ktl::CancellationToken const & cancellationToken,
            /* [out] */ Data::Utilities::OperationData::CSPtr & result) noexcept = 0;

        virtual void Dispose() override;

    private:

        class AsyncGetNextContextImpl;
    };
}

