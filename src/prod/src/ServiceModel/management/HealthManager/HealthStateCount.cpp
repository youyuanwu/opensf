// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/ScopedHeap.h"
#include "Common/SizeEstimationMacros.h"

import std;
import opensf.common.error;
import opensf.common.serialization;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.servicemodel.health;

using namespace Common;
using namespace ServiceModel;
using namespace Management::HealthManager;

INITIALIZE_SIZE_ESTIMATION(HealthStateCount)

HealthStateCount::HealthStateCount()
    : okCount_(0)
    , warningCount_(0)
    , errorCount_(0)
{
}

HealthStateCount::HealthStateCount(std::uint32_t okCount, std::uint32_t warningCount, std::uint32_t errorCount)
    : okCount_(okCount)
    , warningCount_(warningCount)
    , errorCount_(errorCount)
{
}

HealthStateCount::~HealthStateCount()
{
}

HealthStateCount::HealthStateCount(HealthStateCount const & other)
    : okCount_(other.okCount_)
    , warningCount_(other.warningCount_)
    , errorCount_(other.errorCount_)
{
}

HealthStateCount & HealthStateCount::operator = (HealthStateCount const & other)
{
    if (this != &other)
    {
        okCount_ = other.okCount_;
        warningCount_ = other.warningCount_;
        errorCount_ = other.errorCount_;
    }

    return *this;
}

HealthStateCount::HealthStateCount(HealthStateCount && other)
    : okCount_(std::move(other.okCount_))
    , warningCount_(std::move(other.warningCount_))
    , errorCount_(std::move(other.errorCount_))
{
}
            
HealthStateCount & HealthStateCount::operator = (HealthStateCount && other)
{
    if (this != &other)
    {
        okCount_ = std::move(other.okCount_);
        warningCount_ = std::move(other.warningCount_);
        errorCount_ = std::move(other.errorCount_);
    }

    return *this;
}

void HealthStateCount::ToPublicApi(
    /* [in] */ Common::ScopedHeap &,
    /* [out] */ FABRIC_HEALTH_STATE_COUNT & publicHealthCount) const
{
    publicHealthCount.OkCount = okCount_;
    publicHealthCount.WarningCount = warningCount_;
    publicHealthCount.ErrorCount = errorCount_;
}

Common::ErrorCode HealthStateCount::FromPublicApi(
    FABRIC_HEALTH_STATE_COUNT const & publicHealthCount)
{
    okCount_ = publicHealthCount.OkCount;
    warningCount_ = publicHealthCount.WarningCount;
    errorCount_ = publicHealthCount.ErrorCount;
    return ErrorCode::Success();
}

void HealthStateCount::Add(FABRIC_HEALTH_STATE result)
{
    using enum FABRIC_HEALTH_STATE;
    switch (result)
    {
    case FABRIC_HEALTH_STATE_ERROR:
        ++errorCount_;
        break;
    case FABRIC_HEALTH_STATE_WARNING:
        ++warningCount_;
        break;
    case FABRIC_HEALTH_STATE_OK:
        ++okCount_;
        break;
    default:
        Assert::CodingError("unsupported health state {0}", result);
    }
}

void HealthStateCount::AppendCount(HealthStateCount const & other)
{
    okCount_ += other.OkCount;
    warningCount_ += other.WarningCount;
    errorCount_ += other.ErrorCount;
}

void HealthStateCount::WriteTo(/* [in] */ Common::TextWriter & w, Common::FormatOptions const &) const
{
    w.Write("ok:{0}/w:{1}/e:{2}", okCount_, warningCount_, errorCount_);
}

std::string HealthStateCount::AddField(Common::TraceEvent & traceEvent, std::string const & name)
{
    traceEvent.AddField<std::uint64_t>(name + ".ok");
    traceEvent.AddField<std::uint64_t>(name + ".warning");
    traceEvent.AddField<std::uint64_t>(name + ".error");
            
    return "ok:{0}/w:{1}/e:{2}";
}

void HealthStateCount::FillEventData(TraceEventContext & context) const
{
    context.Write<std::uint64_t>(okCount_);
    context.Write<std::uint64_t>(warningCount_);
    context.Write<std::uint64_t>(errorCount_);
}
