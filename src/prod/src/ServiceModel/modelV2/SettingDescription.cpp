//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#include "Common/ErrorCode.h"
#include "Common/SizeEstimationMacros.h"
#include "Common/StringResource.h"
#include "resources/Resources.h"
#include "ServiceModel/ServiceModelMacros.h"

import std;
import opensf.common.formatting;
import opensf.common.serialization;
import opensf.servicemodel.modelv2;

using namespace Common;
using namespace ServiceModel::ModelV2;
using namespace std;

INITIALIZE_SIZE_ESTIMATION(SettingDescription);

bool SettingDescription::operator==(SettingDescription const & other) const
{
    if (this->Name == other.Name
        && this->Value == other.Value)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool SettingDescription::operator!=(SettingDescription const & other) const
{
    return !(*this == other);
}

ErrorCode SettingDescription::TryValidate(wstring const & traceId) const
{
    // TODO: Invalid path
    if (this->Name.empty())
    {
        return ErrorCode(ErrorCodeValue::InvalidArgument, wformatString(GET_MODELV2_RC(NameNotSpecified), traceId));
    }

    if (this->Value.empty())
    {
        return ErrorCode(ErrorCodeValue::InvalidArgument, wformatString(GET_MODELV2_RC(ValueNotSpecified), traceId));
    }

    return ErrorCodeValue::Success;
}
