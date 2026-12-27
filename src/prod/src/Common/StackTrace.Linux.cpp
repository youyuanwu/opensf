// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/StackTrace.h"
#include <windows.h>
#include "Common/DbgHelper.h"

import std;
import opensf.common.formatting;
import opensf.os.diagnostics;

using namespace Common;

void StackTrace::CaptureFromContext( CONTEXT* contextRecord, bool ignoreFirstFrame)
{
}

void StackTrace::WriteTo( TextWriter& w, const Common::FormatOptions& ) const
{
    if (frameCount <= 1)
    {
        w << "Missing frames (frameCount = " << frameCount << ")";
        return;
    }

    BackTrace bt(address, frameCount);
    bt.ResolveSymbols();

    w << bt;
}

std::wstring StackTrace::ToString() const
{
    std::wstring result;
    Common::StringWriter(result).Write(*this);
    return result;
}

void StackTrace::CaptureCurrentPosition()
{
    void * buffer[MAX_FRAME + 1];
    auto frames = opensf::os::capture_stack(buffer);
    frameCount = static_cast<int>(frames.size());
    std::ranges::copy(frames, address);
}
