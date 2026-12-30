// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CollectionTypes.h"

import std;
import opensf.common.tracing;

using namespace Data::TStore;

ktl::StatusCode KBufferComparer::Create(
    /* [in] */ KAllocator & allocator,
    /* [out] */ SPtr & result)
{
    result = _new(INT_COMPARER_TAG, allocator) KBufferComparer();

    if (!result)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    return STATUS_SUCCESS;
}

KBufferComparer::KBufferComparer()
{
}

KBufferComparer::~KBufferComparer()
{
}


int KBufferComparer::Compare(/* [in] */ const KBuffer::SPtr& x, /* [in] */ const KBuffer::SPtr& y) const
{
    return KBufferComparer::CompareBuffers(x, y);
}

int KBufferComparer::CompareBuffers(/* [in] */ const KBuffer::SPtr& x, /* [in] */ const KBuffer::SPtr& y)
{
    if (x == nullptr && y == nullptr)
    {
        return 0;
    }
    else if (x != nullptr && y == nullptr)
    {
        return 1;
    }
    else if (x == nullptr && y != nullptr)
    {
        return -1;
    }

    auto xBuffer = static_cast<unsigned char *>(x->GetBuffer());
    auto yBuffer = static_cast<unsigned char *>(y->GetBuffer());

    std::uint32_t xSize = x->QuerySize();
    std::uint32_t ySize = y->QuerySize();

    std::uint32_t cmpSize = __min(xSize, ySize);
    auto comparison = memcmp(xBuffer, yBuffer, cmpSize);
    
    if (comparison != 0)
    {
        return comparison > 0 ? 1 : -1;
    }

    if (xSize < ySize)
    {
        return -1;
    }
     
    if (xSize > ySize)
    {
        return 1;
    }

    return 0;

}

bool KBufferComparer::Equals(/* [in] */ KBuffer::SPtr & x, /* [in] */ KBuffer::SPtr & y)
{
    return CompareBuffers(x, y) == 0;
}

std::uint32_t KBufferComparer::Hash(/* [in] */ KBuffer::SPtr const & key)
{
    return KChecksum::Crc32(key->GetBuffer(), key->QuerySize(), 0);
}

