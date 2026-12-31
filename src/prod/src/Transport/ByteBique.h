// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
namespace Transport
{
    typedef Common::bique<std::byte> ByteBique;
    typedef Common::bique<std::byte>::iterator ByteBiqueIterator;
    typedef Common::bique<std::byte>::const_iterator ByteBiqueConstIterator;
    typedef Common::BiqueRange<std::byte> ByteBiqueRange;

    extern ByteBique EmptyByteBique;
    extern const ByteBiqueRange EmptyByteBiqueRange;
}
