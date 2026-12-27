// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <ktl.h>
#include <stddef.h>
#include <windows.h>
#include "Common/macro.h"

namespace Common
{
    //
    // Defines the base class for an object that can be allocated by a custom allocator
    // passed in via operator new.
    //
    class AllocableObject
    {
        DENY_COPY(AllocableObject)

    public:
        AllocableObject() {}
        // Preserve the allocator's alignment for the object following the header.
        struct alignas(max_align_t) Header
        {
            KAllocator *allocator;
        };

        static void * operator new(size_t nBytes, KAllocator &ktlAllocator)
        {
            Header* mem = static_cast<Header *>(ktlAllocator.Alloc(nBytes + sizeof(Header)));
            mem->allocator = &ktlAllocator;

            return static_cast<void *>(mem + 1);
        }

        // Placement overload for delete, called when there are exceptions from constructor.
        static void operator delete(void *ptr, KAllocator &)
        {
            operator delete(ptr);
        }

        // Non placement overload for delete called to free this object.
        static void operator delete(void *ptr)
        {
            Header * base = static_cast<Header *>(ptr) - 1;

            base->allocator->Free(static_cast<void *>(base));
        }
    };
}
