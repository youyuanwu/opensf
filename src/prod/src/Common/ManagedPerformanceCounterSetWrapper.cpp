// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ManagedPerformanceCounterSetWrapper.h"

#include <memory>

using namespace Common;


ManagedPerformanceCounterSetWrapper::ManagedPerformanceCounterSetWrapper(std::shared_ptr<PerformanceCounterSet> perfCounterSet) :
perfCounterSet_(perfCounterSet)
{
}

ManagedPerformanceCounterSetWrapper::~ManagedPerformanceCounterSetWrapper(void)
{
}
