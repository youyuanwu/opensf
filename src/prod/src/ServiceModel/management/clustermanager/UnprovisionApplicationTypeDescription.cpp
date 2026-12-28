// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FormatHandler.h"
#include "Common/StringLiteral.h"
#include "Common/StringResource.h"
#include "Common/StringUtility.h"
#include "inc/resourceids.h"

import std;
import opensf.common.error;
import opensf.common.tracing;
import opensf.fabrictypes.internal;
import opensf.servicemodel.upgrades;

using namespace Common;
using namespace ServiceModel;
using namespace std;

using namespace Management::ClusterManager;

StringLiteral const TraceComponent("UnprovisionApplicationTypeDescription");

UnprovisionApplicationTypeDescription::UnprovisionApplicationTypeDescription()
    : appTypeName_()
    , appTypeVersion_()
    , isAsync_(false)
{
}

UnprovisionApplicationTypeDescription::UnprovisionApplicationTypeDescription(
    std::wstring const & appTypeName,
    std::wstring const & appTypeVersion,
    bool isAsync)
    : appTypeName_(appTypeName)
    , appTypeVersion_(appTypeVersion)
    , isAsync_(isAsync)
{
}

UnprovisionApplicationTypeDescription::~UnprovisionApplicationTypeDescription()
{
}

ErrorCode UnprovisionApplicationTypeDescription::FromPublicApi(FABRIC_UNPROVISION_APPLICATION_TYPE_DESCRIPTION const & publicDescription)
{
    TRY_PARSE_PUBLIC_STRING(publicDescription.ApplicationTypeName, appTypeName_);
    TRY_PARSE_PUBLIC_STRING(publicDescription.ApplicationTypeVersion, appTypeVersion_);

    isAsync_ = (publicDescription.Async == 1);
    
    return ErrorCode::Success();
}
