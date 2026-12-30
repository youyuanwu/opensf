// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DiagnosticTypes.h"
#include "Constants.h"

import std;
import opensf.common.tracing;

using namespace Data::TStore;

CheckpointPerformanceCounterWriter::CheckpointPerformanceCounterWriter(/* [in] */ StorePerformanceCountersSPtr & perfCounters)
    : PerformanceCounterWriter(perfCounters != nullptr ? &(perfCounters->CheckpointFileWriteBytesPerSec) : nullptr)
{

}

void CheckpointPerformanceCounterWriter::StartMeasurement()
{
    diskWriteWatch_.Start();
}

void CheckpointPerformanceCounterWriter::StopMeasurement()
{
    diskWriteWatch_.Stop();
}

void CheckpointPerformanceCounterWriter::ResetMeasurement()
{
    diskWriteWatch_.Reset();
}

std::uint64_t CheckpointPerformanceCounterWriter::UpdatePerformanceCounter(/* [in] */ std::uint64_t bytesWritten)
{
    std::uint64_t writeTicks = static_cast<std::uint64_t>(diskWriteWatch_.ElapsedTicks);
    std::uint64_t writeBytesPerSec = bytesWritten * Constants::TicksPerSecond / (writeTicks + 1);

    if (this->IsEnabled())
    {
        this->Value = writeBytesPerSec;
    }

    return writeBytesPerSec;
}
