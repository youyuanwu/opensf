// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DiagnosticTypes.h"
#include "Constants.h"

import std;
import opensf.common.tracing;

using namespace Data::TStore;

PerformanceCounterWriter::PerformanceCounterWriter(/* [in] */ Common::PerformanceCounterData * counterData)
    : counterData_(counterData)
{

}

bool PerformanceCounterWriter::IsEnabled()
{
    return counterData_ != nullptr;
}
