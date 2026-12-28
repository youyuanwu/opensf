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

using namespace Common;
using namespace ServiceModel::ModelV2;

INITIALIZE_SIZE_ESTIMATION(ApplicationScopedVolume)

bool ApplicationScopedVolume::operator==(ApplicationScopedVolume const & other) const
{
    if (!ContainerVolumeRef::operator==(other))
    {
        return false;
    }

    if (!creationParameters_ || !other.creationParameters_)
    {
        return !creationParameters_ && !other.creationParameters_;
    }

    return *creationParameters_ == *other.creationParameters_;
}

bool ApplicationScopedVolume::operator!=(ApplicationScopedVolume const & other) const
{
    return !(*this == other);
}

ErrorCode ApplicationScopedVolume::TryValidate(wstring const &traceId) const
{
    ErrorCode error = ContainerVolumeRef::TryValidate(traceId);
    if (!error.IsSuccess())
    {
        return error;
    }

    if (!creationParameters_)
    {
        return ErrorCode(ErrorCodeValue::InvalidArgument, wformatString(GET_MODELV2_RC(VolumeCreationParametersNotSpecified), GetNextTraceId(traceId, name_)));
    }

    return creationParameters_->Validate(name_);
}

