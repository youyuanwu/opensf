// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/JobQueueConfigSettingsHolder.h"
#include "Common/JobQueueThreads.h"
#include "Common/ProcessInfo.h"

import opensf.os.system;

using namespace Common;

int JobQueueThreads::DefaultCount() noexcept
{
    return static_cast<int>(opensf::os::processor_count());
}

int JobQueueThreads::CurrentId() noexcept
{
    return static_cast<int>(ProcessInfo::CurrentThreadId());
}

JobQueueConfigSettingsHolder::JobQueueConfigSettingsHolder()
{
}

JobQueueConfigSettingsHolder::~JobQueueConfigSettingsHolder()
{
}

JobQueueConfigSettingsHolder::JobQueueConfigSettingsHolder(JobQueueConfigSettingsHolder &&)
{
}

JobQueueConfigSettingsHolder & JobQueueConfigSettingsHolder::operator=(JobQueueConfigSettingsHolder &&)
{
    return *this;
}

int JobQueueConfigSettingsHolder::get_MaxThreadCount() const
{
    int value = this->MaxThreadCountValue;
    return value == 0 ? JobQueueThreads::DefaultCount() : value;
}
