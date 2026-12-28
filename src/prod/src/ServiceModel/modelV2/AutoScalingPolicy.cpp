//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#include <memory>
#include "Common/FormatHandler.h"
#include "Common/SizeEstimationMacros.h"
#include "Common/StringResource.h"
#include "ServiceModel/ServiceModelMacros.h"
#include "inc/resourceids.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.common.serialization;
import opensf.servicemodel.modelv2;

using std::wstring;

using namespace ServiceModel::ModelV2;
using namespace Common;

INITIALIZE_SIZE_ESTIMATION(AutoScalingPolicy);

bool AutoScalingPolicy::operator==(AutoScalingPolicy const & other) const
{
    if (autoScalingName_ == other.autoScalingName_
        && autoScalingTrigger_.get() == other.autoScalingTrigger_.get()
        && autoScalingMechanism_.get() == other.autoScalingMechanism_.get())
    {
        return true;
    }
    else
    {
        return false;
    }
}

Common::ErrorCode AutoScalingPolicy::TryValidate(wstring const &traceId) const
{
    if (!autoScalingTrigger_ || !autoScalingMechanism_ || autoScalingName_.empty())
    {
        return ErrorCodeValue::InvalidServiceScalingPolicy;
    }
    if (autoScalingTrigger_->Kind != AutoScalingTriggerKind::AverageLoad)
    {
        return Common::ErrorCode(Common::ErrorCodeValue::InvalidArgument, wformatString(GET_MODELV2_RC(TriggerNotSupported), traceId));
    }
    if (autoScalingMechanism_->Kind != AutoScalingMechanismKind::AddRemoveReplica)
    {
        return Common::ErrorCode(Common::ErrorCodeValue::InvalidArgument, wformatString(GET_MODELV2_RC(MechanismNotSupported), traceId));
    }
    auto error = autoScalingMechanism_->Validate();
    if (!error.IsSuccess())
    {
        return error;
    }
    error = autoScalingTrigger_->Validate();
    if (!error.IsSuccess())
    {
        return error;
    }

    return Common::ErrorCodeValue::Success;
}
