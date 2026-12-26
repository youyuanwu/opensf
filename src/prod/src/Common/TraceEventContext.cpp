// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TraceEventContext.h"

#include <stddef.h>
#include <strsafe.h>
#include "Common/IntegerTypes.h"
#include "Common/TraceEvent.h"

using namespace Common;

uint16 TraceEventContext::GenerateContextSequenceId(size_t count)
{
    return TraceEvent::GenerateContextSequenceId(count);
}

void TraceEventContext::WriteTraits<LPCWSTR>::Write(TraceEventContext & context, LPCWSTR t)
{
    // Skip invalid strings without asserting: assertions themselves emit traces.
    size_t length = 0;
    if (t && SUCCEEDED(::StringCchLengthW(t, STRSAFE_MAX_CCH, &length)))
    {
        context.SetEventData(t, (length + 1) * sizeof(WCHAR));
    }
}

void* TraceEventContext::GetExternalBuffer(size_t size)
{
    void* result;

    if (size <= externalAvailable_)
    {
        result = externalBuffer_ + externalUsed_;
        externalUsed_ += size;
        externalAvailable_ -= size;
    }
    else
    {
        size_t newSize = externalUsed_ + size + BufferSize;
        char* newBuffer = new char[newSize];
        // TODO: handle allocation failure

        if (externalUsed_)
        {
            memcpy_s(newBuffer, newSize, externalBuffer_, externalUsed_);
            delete[] externalBuffer_;
        }

        externalBuffer_ = newBuffer;
        result = externalBuffer_ + externalUsed_;
        externalUsed_ += size;
        externalAvailable_ = BufferSize;
    }

    return result;
}
