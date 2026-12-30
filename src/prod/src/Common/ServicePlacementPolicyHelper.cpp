// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ServicePlacementPolicyHelper.h"

import std;
import opensf.common.strings;

using namespace std;
using namespace Common;

SfResult ServicePlacementPolicyHelper::PolicyDescriptionToPlacementConstraints(
    /* [in] */ const FABRIC_PLACEMENT_POLICY_TYPE & policyType,
    /* [in] */ const std::wstring & domainName,
    /* [out] */ std::wstring & placementConstraints
    )
{
    switch (policyType)
    {
    case FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_INVALID_DOMAIN:
        {
            placementConstraints.append(L"FaultDomain !^ ");
            placementConstraints.append(domainName);
            break;
        }
    case FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_REQUIRED_DOMAIN:
        {
            placementConstraints.append(L"FaultDomain ^ ");
            placementConstraints.append(domainName);
            break;
        }
    case FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_PREFERRED_PRIMARY_DOMAIN:
        {
            placementConstraints.append(L"FaultDomain ^P ");
            placementConstraints.append(domainName);
            break;
        }
    case FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_REQUIRED_DOMAIN_DISTRIBUTION:
        {
            placementConstraints.append(L"FDPolicy ~ Nonpacking ");
            break;
        }
    case FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_NONPARTIALLY_PLACE_SERVICE:
        {
            placementConstraints.append(L"PlacePolicy ~ NonPartially");
            break;
           }

    default:
        return HResultValues::InvalidArgument;
    }

    return HResultValues::Success;
}

SfResult ServicePlacementPolicyHelper::PolicyDescriptionToDomainName(
    /* [in] */ const FABRIC_SERVICE_PLACEMENT_POLICY_DESCRIPTION & placementPolicyDescription,
    /* [out] */ std::wstring & domainName)
{
    switch (placementPolicyDescription.Type)
    {
    case FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_INVALID_DOMAIN:
        {
            auto policyDomain = reinterpret_cast<FABRIC_PLACEMENT_POLICY_INVALID_DOMAIN_DESCRIPTION*>(placementPolicyDescription.Value);
            auto hr = StringUtility::LpcwstrToWstring(policyDomain->InvalidFaultDomain, true, domainName);
            if (hr < 0) { return hr; }
            break;
        }
    case FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_REQUIRED_DOMAIN:
        {
            auto policyDomain = reinterpret_cast<FABRIC_PLACEMENT_POLICY_REQUIRED_DOMAIN_DESCRIPTION*>(placementPolicyDescription.Value);
            auto hr = StringUtility::LpcwstrToWstring(policyDomain->RequiredFaultDomain, true, domainName);
            if (hr < 0) { return hr; }
            break;
        }
    case FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_PREFERRED_PRIMARY_DOMAIN:
        {
            auto policyDomain = reinterpret_cast<FABRIC_PLACEMENT_POLICY_PREFERRED_PRIMARY_DOMAIN_DESCRIPTION*>(placementPolicyDescription.Value);
            auto hr = StringUtility::LpcwstrToWstring(policyDomain->PreferredPrimaryFaultDomain, true, domainName);
            if (hr < 0) { return hr; }
            break;
        }
    case FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_REQUIRED_DOMAIN_DISTRIBUTION:
        {
            break;
        }
    case FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_NONPARTIALLY_PLACE_SERVICE:
        {
            break;
        }

    default:
        return HResultValues::InvalidArgument;
    }

    return HResultValues::Success;

}

bool ServicePlacementPolicyHelper::IsValidPlacementPolicyType(const FABRIC_PLACEMENT_POLICY_TYPE & policyType)
{
    return (policyType == FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_INVALID_DOMAIN ||
        policyType == FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_REQUIRED_DOMAIN ||
        policyType == FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_PREFERRED_PRIMARY_DOMAIN ||
        policyType == FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_REQUIRED_DOMAIN_DISTRIBUTION ||
        policyType == FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_NONPARTIALLY_PLACE_SERVICE
        );
}
