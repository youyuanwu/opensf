// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <ktl.h>
#include "data/IComparer.h"
#include "AllocationTags.h"
#include "NotificationKey.h"
#include "NotificationKeyComparer.h"

import std;

using namespace Data::LoggingReplicator;
using namespace ktl;

ktl::StatusCode NotificationKeyComparer::Create(/* [in] */ KAllocator & allocator, /* [out] */ SPtr & result) noexcept
{
    result = _new(NOTIFICATION_KEY_COMPARER_TAG, allocator) NotificationKeyComparer();

    if (result == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    if (!ktl::status::succeeded(result->Status()))
    {
        return (SPtr(std::move(result)))->Status();
    }

    return STATUS_SUCCESS;
}

int NotificationKeyComparer::Compare(/* [in] */ const NotificationKey::SPtr & x, /* [in] */ const NotificationKey::SPtr & y) const
{
    if (x->StateProviderId == y->StateProviderId && x->VisibilitySeqeuenceNumber == y->VisibilitySeqeuenceNumber)
    {
        return 0;
    }

    if (x->StateProviderId < y->StateProviderId)
    {
        return -1;
    }

    if (x->StateProviderId > y->StateProviderId)
    {
        return 1;
    }

    if (x->VisibilitySeqeuenceNumber < y->VisibilitySeqeuenceNumber)
    {
        return -1;
    }

    return 1;
}

NotificationKeyComparer::NotificationKeyComparer()
{
}

NotificationKeyComparer::~NotificationKeyComparer()
{
}
