// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>
#include "Common/Win32Types.h"
#if defined(OPENSF_IMPORT_FABRIC_TYPES)
import opensf.fabrictypes;
#else
#include <FabricTypes.h>
#include "Common/HResultValues.h"
#endif

namespace Common
{
    struct ServicePlacementPolicyHelper
    {
    public:

        static Win32Long PolicyDescriptionToPlacementConstraints(
            const FABRIC_PLACEMENT_POLICY_TYPE & policyType,
            const std::wstring & domainName,
            std::wstring & placementConstraints
            );

        static Win32Long PolicyDescriptionToDomainName(
            const FABRIC_SERVICE_PLACEMENT_POLICY_DESCRIPTION & placementPolicyDescription,
            std::wstring & domainName
            );

        static bool IsValidPlacementPolicyType(const FABRIC_PLACEMENT_POLICY_TYPE & policyType);

    };
}
