// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace ServiceModel
{
    class ComposeDeploymentStatusQueryDescription : public Serialization::FabricSerializable
    {
        DENY_COPY(ComposeDeploymentStatusQueryDescription)

    public:
        ComposeDeploymentStatusQueryDescription();

        ComposeDeploymentStatusQueryDescription(
            std::wstring && continuationToken,
            std::int64_t maxResults);

        ComposeDeploymentStatusQueryDescription(
            std::wstring && deploymentNameFilter_,
            std::wstring && continuationToken);

        Common::ErrorCode FromPublicApi(FABRIC_COMPOSE_DEPLOYMENT_STATUS_QUERY_DESCRIPTION const & queryDesc);

        __declspec(property(get=get_DeploymentNameFilter)) std::wstring const & DeploymentNameFilter;
        std::wstring const & get_DeploymentNameFilter() const { return deploymentNameFilter_; }

        __declspec(property(get=get_ContinuationToken)) std::wstring ContinuationToken;
        std::wstring const & get_ContinuationToken() const { return continuationToken_; }

        __declspec(property(get=get_MaxResults)) std::int64_t MaxResults;
        std::int64_t get_MaxResults() const { return maxResults_; }

    private:
        std::wstring deploymentNameFilter_;
        std::wstring continuationToken_;
        std::int64_t maxResults_;
    };
}
