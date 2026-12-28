// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TimeSpan.h"
#include "Common/IntegerTypes.h"

import std;
import opensf.common.formatting;
import opensf.hosting.ipc;

using namespace std;
using namespace Common;
using namespace Hosting2;

DockerProcessTerminatedNotification::DockerProcessTerminatedNotification()
    : exitCode_(),
    continuousFailureCount_(),
    nextStartTime_()
{
}

DockerProcessTerminatedNotification::DockerProcessTerminatedNotification(
    uint32 exitCode,
    uint32 continuousFailureCount,
    TimeSpan nextStartTime)
    : exitCode_(exitCode),
    continuousFailureCount_(continuousFailureCount),
    nextStartTime_(nextStartTime)
{
}

void DockerProcessTerminatedNotification::WriteTo(TextWriter & w, FormatOptions const &) const
{
    w.Write("DockerProcessTerminatedNotification { ");
    w.Write("ExitCode = {0}", exitCode_);
    w.Write("ContinousFailureCount = {0}", continuousFailureCount_);
    w.Write("NextStartTime = {0}", nextStartTime_);
    w.Write("}");
}
