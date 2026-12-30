// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/Win32Types.h"
#include "data/utilities/IDisposable.h"

namespace TxnReplicator
{
    // encapsulates a stream of OperationData objects that are exchanged between Primary replica and Secondary replica.
    // Objects that implement IOperationDataStream are used during the copy process.
    // Both the copy context GetCopyContext method that is sent from the Secondary replica to the Primary replica 
    // and the copy state GetCopyState(LONG64, IOperationDataStream) method implement the IOperationDataStream interface.
    struct IOperationDataStream
        : public Data::Utilities::IDisposable
    {
        K_SHARED_INTERFACE(IOperationDataStream)

    public:

        //
        // GetNextAsync operation
        //
        // Gets the next OperationData object from the IOperationDataStream
        // cancellationToken: Provides a mechanism to cancel the asynchronous operation.
        // Returns Awaitable of type OperationData
        // Returning null indicates to the system that the transfer is complete.
        //
        class AsyncGetNextContext;
        virtual Common::SfResult CreateAsyncGetNextContext(/* [out] */ KSharedPtr<AsyncGetNextContext> & asyncContext) noexcept = 0;
    };
}
