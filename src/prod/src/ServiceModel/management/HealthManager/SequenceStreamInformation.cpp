// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/SizeEstimationMacros.h"

import std;
import opensf.common.formatting;
import opensf.common.serialization;
import opensf.fabrictypes;
import opensf.servicemodel.health;

using namespace Common;
using namespace Management::HealthManager;

INITIALIZE_SIZE_ESTIMATION(SequenceStreamInformation)

SequenceStreamInformation::SequenceStreamInformation()
    : kind_(FABRIC_HEALTH_REPORT_KIND::FABRIC_HEALTH_REPORT_KIND_INVALID)
    , sourceId_()
    , instance_(0)
    , fromLsn_(0)
    , upToLsn_(0)
    , reportCount_(0)
    , invalidateLsn_(opensf::invalid_sequence_number)
{
}

SequenceStreamInformation::SequenceStreamInformation(
    FABRIC_HEALTH_REPORT_KIND kind,
    std::wstring const & sourceId,
    FABRIC_INSTANCE_ID instance,
    FABRIC_SEQUENCE_NUMBER fromLsn,
    FABRIC_SEQUENCE_NUMBER upToLsn,
    std::uint64_t reportCount,
    FABRIC_SEQUENCE_NUMBER invalidateLsn)
    : kind_(kind)
    , sourceId_(sourceId)
    , instance_(instance)
    , fromLsn_(fromLsn)
    , upToLsn_(upToLsn)
    , reportCount_(reportCount)
    , invalidateLsn_(invalidateLsn)
{
    ASSERT_IF(fromLsn <= opensf::invalid_sequence_number, "SequenceStreamInformation: fromLsn {0} is not valid", fromLsn);
    ASSERT_IF(fromLsn >= upToLsn, "SequenceStreamInformation: invalid relation between fromLsn {0} and upToLsn {1}", fromLsn, upToLsn);
}

SequenceStreamInformation::SequenceStreamInformation(
    FABRIC_HEALTH_REPORT_KIND kind,
    std::wstring const & sourceId,
    FABRIC_INSTANCE_ID instance)
    : kind_(kind)
    , sourceId_(sourceId)
    , instance_(instance)
    , fromLsn_(opensf::invalid_sequence_number)
    , upToLsn_(opensf::invalid_sequence_number)
    , reportCount_(0)
    , invalidateLsn_(opensf::invalid_sequence_number)
{
}

SequenceStreamInformation::~SequenceStreamInformation()
{
}

SequenceStreamInformation::SequenceStreamInformation(SequenceStreamInformation const & other)
    : kind_(other.kind_)
    , sourceId_(other.sourceId_)
    , instance_(other.instance_)
    , fromLsn_(other.fromLsn_)
    , upToLsn_(other.upToLsn_)
    , reportCount_(other.reportCount_)
    , invalidateLsn_(other.invalidateLsn_)
{
}

SequenceStreamInformation & SequenceStreamInformation::operator = (SequenceStreamInformation const & other)
{
    if (this != &other)
    {
        kind_ = other.kind_;
        sourceId_ = other.sourceId_;
        instance_ = other.instance_;
        fromLsn_ = other.fromLsn_;
        upToLsn_ = other.upToLsn_;
        reportCount_ = other.reportCount_;
        invalidateLsn_ = other.invalidateLsn_;
    }

    return *this;
}

SequenceStreamInformation::SequenceStreamInformation(SequenceStreamInformation && other)
    : kind_(std::move(other.kind_))
    , sourceId_(std::move(other.sourceId_))
    , instance_(std::move(other.instance_))
    , fromLsn_(std::move(other.fromLsn_))
    , upToLsn_(std::move(other.upToLsn_))
    , reportCount_(std::move(other.reportCount_))
    , invalidateLsn_(std::move(other.invalidateLsn_))
{
}

SequenceStreamInformation & SequenceStreamInformation::operator = (SequenceStreamInformation && other)
{
    if (this != &other)
    {
        kind_ = std::move(other.kind_);
        sourceId_ = std::move(other.sourceId_);
        instance_ = std::move(other.instance_);
        fromLsn_ = std::move(other.fromLsn_);
        upToLsn_ = std::move(other.upToLsn_);
        reportCount_ = std::move(other.reportCount_);
        invalidateLsn_ = std::move(other.invalidateLsn_);
    }

    return *this;
}

bool SequenceStreamInformation::IsForInstanceUpdate() const
{
    return (upToLsn_ == opensf::invalid_sequence_number);
}

void SequenceStreamInformation::WriteTo(/* [in] */ Common::TextWriter& writer, FormatOptions const &) const
{
    writer.Write(
        "{0}+{1}:{2} [{3}, {4}): {5} reports, invalidate: {6}", 
        wformatString(kind_),
        sourceId_,
        instance_,
        fromLsn_,
        upToLsn_,
        reportCount_,
        invalidateLsn_);
}

std::wstring SequenceStreamInformation::ToString() const
{
    return wformatString(*this);
}
