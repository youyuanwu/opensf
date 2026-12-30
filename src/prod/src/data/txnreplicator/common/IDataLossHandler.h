// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    struct IDataLossHandler
    {
        K_SHARED_INTERFACE(IDataLossHandler)

    public:
        virtual  ktl::Awaitable<bool> DataLossAsync(/* [in] */ ktl::CancellationToken const & cancellationToken) = 0;
    };
}
