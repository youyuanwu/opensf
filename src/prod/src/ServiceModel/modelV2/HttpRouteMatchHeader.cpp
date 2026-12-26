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

INITIALIZE_SIZE_ESTIMATION(HttpRouteMatchHeader)

ErrorCode HttpRouteMatchHeader::TryValidate(wstring const &traceId) const
{
    if (name_.empty())
    {
        return ErrorCode(ErrorCodeValue::InvalidArgument, wformatString(GET_MODELV2_RC(NameNotSpecified), traceId));
    }

    return ErrorCodeValue::Success;
}

void HttpRouteMatchHeader::WriteTo(__in TextWriter & w, FormatOptions const &) const
{
    w.Write(
        "{0}",
        Name);
}
