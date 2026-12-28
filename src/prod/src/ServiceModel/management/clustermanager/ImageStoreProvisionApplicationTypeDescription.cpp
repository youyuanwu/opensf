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

StringLiteral const TraceComponent("ImageStoreProvisionApplicationTypeDescription");

ImageStoreProvisionApplicationTypeDescription::ImageStoreProvisionApplicationTypeDescription() 
    : ProvisionApplicationTypeDescriptionBase(FABRIC_PROVISION_APPLICATION_TYPE_KIND_IMAGE_STORE_PATH)
    , appTypeBuildPath_()
    , applicationPackageCleanupPolicy_(ApplicationPackageCleanupPolicy::Enum::Invalid)
{ 
}

ImageStoreProvisionApplicationTypeDescription::~ImageStoreProvisionApplicationTypeDescription()
{
}

Common::ErrorCode ImageStoreProvisionApplicationTypeDescription::FromPublicApi(
    FABRIC_PROVISION_APPLICATION_TYPE_DESCRIPTION const & publicDescription)
{
    // Build path can have up to MaxFilePathSize length
    TRY_PARSE_PUBLIC_STRING_PER_SIZE_NOT_NULL(publicDescription.BuildPath, appTypeBuildPath_, ParameterValidator::MaxFilePathSize);

    isAsync_ = (publicDescription.Async == 1);

    if (publicDescription.Reserved != nullptr)
    {
        auto ex1 = static_cast<FABRIC_PROVISION_APPLICATION_TYPE_DESCRIPTION_EX1*>(publicDescription.Reserved);
        applicationPackageCleanupPolicy_ = ApplicationPackageCleanupPolicy::FromPublicApi(ex1->ApplicationPackageCleanupPolicy);
    }

    return ErrorCode::Success();
}
