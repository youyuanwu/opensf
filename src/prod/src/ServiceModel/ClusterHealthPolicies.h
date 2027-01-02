// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    // Class used by HttpGateway to serialize POST body for cluster health policy and app health policy map
    struct ClusterHealthPolicies 
        : public Serialization::FabricSerializable
    {
    private:
        DENY_COPY(ClusterHealthPolicies);
    public:
        ClusterHealthPolicies();

        ClusterHealthPolicies(ClusterHealthPolicies && other) = default;
        ClusterHealthPolicies & operator = (ClusterHealthPolicies && other) = default;

        FABRIC_FIELDS_02(ApplicationHealthPolicies, ClusterHealthPolicyEntry);

        std::map<std::wstring, ApplicationHealthPolicy> ApplicationHealthPolicies;
        ClusterHealthPolicy ClusterHealthPolicyEntry;

        static constexpr auto json_fields = std::tuple{
            "ApplicationHealthPolicyMap", Common::JsonWireMember<&ClusterHealthPolicies::ApplicationHealthPolicies>{},
            "ClusterHealthPolicy", &ClusterHealthPolicies::ClusterHealthPolicyEntry};
    };
}

