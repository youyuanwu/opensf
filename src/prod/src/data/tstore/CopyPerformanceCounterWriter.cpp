// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DiagnosticTypes.h"
#include "Constants.h"

import std;
import opensf.common.tracing;

using namespace Data::TStore;

CopyPerformanceCounterWriter::CopyPerformanceCounterWriter(/* [in] */ StorePerformanceCountersSPtr & perfCounters)
    : PerformanceCounterWriter(perfCounters != nullptr ? &(perfCounters->CopyDiskTransferBytesPerSec) : nullptr)
    , totalDiskTransferBytes_(0)
    , totalDiskTransferTicks_(0)
    , deltaDiskTransferBytes_(0)
{

}

void CopyPerformanceCounterWriter::StartMeasurement()
{
    diskTransferWatch_.Start();
}

void CopyPerformanceCounterWriter::StopMeasurement(/* [in] */ std::uint32_t bytesTransferred)
{
    diskTransferWatch_.Stop();
    deltaDiskTransferBytes_ += static_cast<std::uint64_t>(bytesTransferred);

    if (deltaDiskTransferBytes_ >= DiskTransferBytesThreshold)
    {
        UpdatePerformanceCounter();
    }
}

void CopyPerformanceCounterWriter::UpdatePerformanceCounter()
{
    auto deltaDiskTransferTicks = static_cast<std::uint64_t>(diskTransferWatch_.ElapsedTicks);

    if (this->IsEnabled() && deltaDiskTransferBytes_ > 0)
    {
        this->Value = GetBytesPerSecond(deltaDiskTransferBytes_, deltaDiskTransferTicks);
    }

    totalDiskTransferBytes_ += deltaDiskTransferBytes_;
    totalDiskTransferTicks_ += deltaDiskTransferTicks;
    diskTransferWatch_.Reset();
    deltaDiskTransferBytes_ = 0;
}

std::uint64_t CopyPerformanceCounterWriter::GetBytesPerSecond(/* [in] */ std::uint64_t bytes, /* [in] */ std::uint64_t ticks)
{
    return bytes * Constants::TicksPerSecond / (ticks + 1);
}

std::uint64_t const CopyPerformanceCounterWriter::DiskTransferBytesThreshold = 10 * 1024 * 1024;
