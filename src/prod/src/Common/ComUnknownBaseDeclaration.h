// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <utility>
#include <stddef.h>
#include <Unknwn.h>
#include <winerror.h>
#include "Common/macro.h"
#include <atomic>
#include "Common/ComUtility.h"
#include "Common/ComPointer.h"
#include "Common/ComInterfaceMacros.h"

namespace Common
{
    class ComUnknownBase
    {
        DENY_COPY(ComUnknownBase);

    protected:
        ComUnknownBase();
        virtual ~ComUnknownBase();

        ULONG STDMETHODCALLTYPE BaseAddRef(void);
        ULONG STDMETHODCALLTYPE BaseRelease(void);

        // Adds a reference if the current ref-count is >0 and is no-op if the ref-count is 0.
        // This can be safely called concurrently with the COM object destructor.
        //
        // Returns the current ref-count, which will be 0 iff the ref-count was already 0.
        // If this returns 0 the caller MUST NOT call Release, and if this returns non-zero
        // the caller MUST call Release.
        //
        // This enables a COM object to fire events safely where the event state includes a reference
        // to the COM object.  The COM object needs to be allowed to go to 0 ref count, but at the
        // same time when a new event is getting ready to fire, it needs to add a ref count.  To do
        // this safely, two guarantees must be met:
        // 1) The destructor of the COM object must coordinate to ensure that no more events attempt
        //    to use the COM object after the destructor has run.
        // 2) Events must avoid adding a reference if the ref count is already 0.
        // This method helps guarantee #2.  It is up to the COM object implementation to guarantee #1.
        ULONG STDMETHODCALLTYPE BaseTryAddRef(void);

    private:
        std::atomic<ULONG> refCount_{1};
    };
}
