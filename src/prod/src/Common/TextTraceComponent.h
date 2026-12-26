// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/TraceTaskCodes.h"

namespace Common
{
    class TextTraceWriter;
    class TextLevelTraceWriter;

    template <TraceTaskCodes::Enum id>
    class TextTraceComponent
    {
    public:
        static const TextTraceWriter WriteError;
        static const TextTraceWriter WriteWarning;
        static const TextTraceWriter WriteInfo;
        static const TextTraceWriter WriteNoise;
        static const TextLevelTraceWriter WriteTrace;
    };
}
