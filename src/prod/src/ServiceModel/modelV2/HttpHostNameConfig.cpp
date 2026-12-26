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

INITIALIZE_SIZE_ESTIMATION(HttpHostNameConfig)

ErrorCode HttpHostNameConfig::TryValidate(wstring const &traceId) const
{
    ErrorCode error = ErrorCodeValue::Success;

    if (routes_.empty())
    {
        return ErrorCode(ErrorCodeValue::InvalidArgument, wformatString(GET_MODELV2_RC(HttpRoutesNotSpecified), traceId));
    }

    for (auto &route : routes_)
    {
        error = route.TryValidate(traceId);
        if (!error.IsSuccess())
        {
            return error;
        }
    }

    return error;
}

void HttpHostNameConfig::WriteTo(__in TextWriter & w, FormatOptions const &) const
{
    w.Write(
        "{0}",
        Name);
}
