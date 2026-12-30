// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    struct IVersionProvider
    {
        K_SHARED_INTERFACE(IVersionProvider)
        K_WEAKREF_INTERFACE(IVersionProvider)

    public:
        virtual ktl::StatusCode GetVersion(/* [out] */ std::int64_t & version) const noexcept = 0;
    };
}
