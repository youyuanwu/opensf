// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "Common/SizeEstimationMacros.h"
#include "Common/StringLiteral.h"
#include "Common/StringResource.h"
#include "ServiceModel/ServiceModelMacros.h"
#include "inc/resourceids.h"

import std;
import opensf.common.error;
import opensf.common.serialization;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.fabrictypes.internal;
import opensf.servicemodel.modelv2;

using std::wstring;

using namespace Common;
using namespace ServiceModel::ModelV2;

INITIALIZE_SIZE_ESTIMATION(NetworkRef)

StringLiteral const TraceSource("NetworkRef");

bool NetworkRef::operator==(NetworkRef const & other) const
{
    if (!(this->Name == other.Name))
    {
        return false;
    }

    return this->EndpointRefs == other.EndpointRefs;
}

ErrorCode NetworkRef::TryValidate(wstring const & traceId) const
{
    if (Name.empty())
    {
        return ErrorCode(ErrorCodeValue::InvalidArgument, wformatString(GET_MODELV2_RC(NameNotSpecified), traceId));
    }

    return ErrorCodeValue::Success;
}

ErrorCode NetworkRef::FromPublicApi(
    NETWORK_REF const & publicNetworkRef)
{
    auto hr = StringUtility::LpcwstrToWstring(publicNetworkRef.Name, true /* acceptNull */, Name);
    if (hr < 0)
    {
        auto error = ErrorCode::FromHResult(hr);
        Trace.WriteInfo(TraceSource, "Error parsing NetworkRef name escription in FromPublicAPI: {0}", error);
        return error;
    }

    return ErrorCodeValue::Success;
}

void NetworkRef::ToPublicApi(
    /* [in] */ ScopedHeap & heap,
    /* [out] */ NETWORK_REF & publicNetworkRef) const
{
    publicNetworkRef.Name = heap.AddString(this->Name);
    publicNetworkRef.Reserved = nullptr;
}
