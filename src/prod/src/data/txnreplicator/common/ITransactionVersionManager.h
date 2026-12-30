// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    struct ITransactionVersionManager
    {
        K_SHARED_INTERFACE(ITransactionVersionManager)

    public:
        virtual ktl::Awaitable<ktl::StatusCode> RegisterAsync(/* [out] */ std::int64_t & versionNumber) noexcept = 0;

        virtual ktl::StatusCode UnRegister(std::int64_t visibilityVersionNumber) noexcept = 0;
    };
}
