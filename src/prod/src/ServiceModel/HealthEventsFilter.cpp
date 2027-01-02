// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/JsonUInt32.h"

import std;
import opensf.common.error;
import opensf.fabrictypes;
import opensf.json;
import opensf.servicemodel.health;

using namespace Common;
using namespace ServiceModel;

namespace ServiceModel
{
    struct HealthMaskJson
    {
        HealthStateFilterMask HealthStateFilter;
    };

    struct HealthMaskInput
    {
        JsonUInt32Input HealthStateFilter;
    };
}

HealthEventsFilter::HealthEventsFilter()
    : healthStateFilter_(0)
{
}

HealthEventsFilter::HealthEventsFilter(HealthStateFilterMask healthStateFilter)
    : healthStateFilter_(healthStateFilter)
{
}

HealthEventsFilter::~HealthEventsFilter()
{
}

bool HealthEventsFilter::IsRespected(FABRIC_HEALTH_STATE eventState) const
{
    return HealthStateFilterHelper::StateRespectsFilter(healthStateFilter_, eventState);
}

bool HealthEventsFilter::IsRespected(HealthEvent const & event) const
{
    return HealthStateFilterHelper::StateRespectsFilter(healthStateFilter_, event.State);
}

bool HealthStateFilterHelper::StateRespectsFilter(HealthStateFilterMask filter, FABRIC_HEALTH_STATE state, bool returnAllOnDefault)
{
    using enum FABRIC_HEALTH_STATE;
    using enum FABRIC_HEALTH_STATE_FILTER;

    if (filter == FABRIC_HEALTH_STATE_FILTER_ALL)
    {
        return true;
    }
    
    if (filter == FABRIC_HEALTH_STATE_FILTER_DEFAULT)
    {
        // Default can mean either all (for health queries) or none (for health state chunk queries)
        return returnAllOnDefault;
    }

    if (filter == FABRIC_HEALTH_STATE_FILTER_NONE)
    {
        return false;
    }

    bool isRespected = false;
    if ((filter & FABRIC_HEALTH_STATE_FILTER_OK) != 0)
    {
        isRespected |= (state == FABRIC_HEALTH_STATE_OK);
    }

    if ((filter & FABRIC_HEALTH_STATE_FILTER_WARNING) != 0)
    {
        isRespected |= (state == FABRIC_HEALTH_STATE_WARNING);
    }

    if ((filter & FABRIC_HEALTH_STATE_FILTER_ERROR) != 0)
    {
        isRespected |= (state == FABRIC_HEALTH_STATE_ERROR);
    }

    return isRespected;
}

ErrorCode HealthEventsFilter::FromPublicApi(FABRIC_HEALTH_EVENTS_FILTER const & publicHealthEventsFilter)
{
    healthStateFilter_ = publicHealthEventsFilter.HealthStateFilter;

    return ErrorCode::Success();
}

std::wstring HealthStateFilterHelper::ToJsonString(HealthStateFilterMask mask)
{
    return opensf::json::write_legacy_utf16(HealthMaskJson{mask}).value_or(L"");
}

ErrorCode HealthStateFilterHelper::FromJsonString(std::wstring const & str, HealthStateFilterMask & mask)
{
    auto input = opensf::json::read_legacy_object<HealthMaskInput>(str);
    if (!input || !TryReadJsonUInt32(input->HealthStateFilter, mask))
    {
        return ErrorCodeValue::SerializationError;
    }
    return ErrorCode::Success();
}

std::wstring HealthEventsFilter::ToString() const
{
    return HealthStateFilterHelper::ToJsonString(healthStateFilter_);
}

ErrorCode HealthEventsFilter::FromString(
    std::wstring const & str,
    /* [out] */ HealthEventsFilter & eventsFilter)
{
    return HealthStateFilterHelper::FromJsonString(str, eventsFilter.healthStateFilter_);
}
