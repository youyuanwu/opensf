// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FabricSerializer.h"
#include "Common/CommonConfig.h"
#include "Common/Global.h"
#include "ServiceModel/ReplicationConfigTypes.h"
#include "ServiceModel/HealthReportTypes.h"
#include "ServiceModel/ClusterHealthPolicy.h"
#include "ServiceModel/ClusterUpgradeHealthPolicy.h"
#include "ManagementConfig.h"

import std;

using namespace Common;
using namespace Management;

DEFINE_SINGLETON_COMPONENT_CONFIG(ManagementConfig)

GlobalWString const ManagementConfig::ApplicationTypeMaxPercentUnhealthyApplicationsPrefix = make_global<std::wstring>(L"ApplicationTypeMaxPercentUnhealthyApplications-");

ServiceModel::ClusterHealthPolicy ManagementConfig::GetClusterHealthPolicy() const
{
    auto clusterHealthPolicy = ServiceModel::ClusterHealthPolicy(
        this->ConsiderWarningAsError,
        static_cast<unsigned char>(this->MaxPercentUnhealthyNodes),
        static_cast<unsigned char>(this->MaxPercentUnhealthyApplications));

    // Check if there are any per app type entries defined
    StringMap clusterHealthPolicyEntries;
    this->GetKeyValues(L"HealthManager/ClusterHealthPolicy", clusterHealthPolicyEntries);
    for (auto it = clusterHealthPolicyEntries.begin(); it != clusterHealthPolicyEntries.end(); ++it)
    {
        if (StringUtility::StartsWithCaseInsensitive<std::wstring>(it->first, *ApplicationTypeMaxPercentUnhealthyApplicationsPrefix))
        {
            // Get the application type name and the value
            std::wstring appTypeName = it->first;
            StringUtility::Replace<std::wstring>(appTypeName, *ApplicationTypeMaxPercentUnhealthyApplicationsPrefix, L"");
            
            int value;
            if (!StringUtility::TryFromWString<int>(it->second, value))
            {
                Assert::CodingError("Cluster manifest validation error: {0}: Error parsing app type MaxPercentUnhealthyApplication {1} as int", it->first, it->second);
            }

            auto error = clusterHealthPolicy.AddApplicationTypeHealthPolicy(std::move(appTypeName), static_cast<unsigned char>(value));
            ASSERT_IFNOT(error.IsSuccess(), "Cluster manifest validation error: {0}: Error parsing app type MaxPercentUnhealthyApplication {1}", it->first, it->second);
        }
    }

    return clusterHealthPolicy;
}

ServiceModel::ClusterUpgradeHealthPolicy ManagementConfig::GetClusterUpgradeHealthPolicy() const
{
    return ServiceModel::ClusterUpgradeHealthPolicy(
        static_cast<unsigned char>(this->MaxPercentDeltaUnhealthyNodes),
        static_cast<unsigned char>(this->MaxPercentUpgradeDomainDeltaUnhealthyNodes));
}

void ManagementConfig::GetSections(StringCollection & sectionNames) const
{
    this->FabricGetConfigStore().GetSections(sectionNames);
}

void ManagementConfig::GetKeyValues(std::wstring const & section, StringMap & entries) const
{
    ComponentConfig::GetKeyValues(section, entries);
}
