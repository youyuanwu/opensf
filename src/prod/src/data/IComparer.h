// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    template <typename TKey>
    struct IComparer
    {
        K_SHARED_INTERFACE(IComparer);

    public:

        virtual int Compare(/* [in] */ const TKey& x, /* [in] */ const TKey& y) const = 0;
    };
}
