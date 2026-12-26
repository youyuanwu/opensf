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

using std::wstring;

using namespace Common;
using namespace ServiceModel::ModelV2;

INITIALIZE_SIZE_ESTIMATION(HttpRouteMatchPath)

ErrorCode HttpRouteMatchPath::TryValidate(wstring const &traceId) const
{
    if (value_.empty())
    {
        return ErrorCode(ErrorCodeValue::InvalidArgument, wformatString(GET_MODELV2_RC(ValueNotSpecified), traceId));
    }

    if (type_ == PathMatchType::Enum::Invalid)
    {
        return ErrorCode(ErrorCodeValue::InvalidArgument, wformatString(GET_MODELV2_RC(PathMatchTypeNotSpecified), traceId));
    }

    return ErrorCode::Success();
}