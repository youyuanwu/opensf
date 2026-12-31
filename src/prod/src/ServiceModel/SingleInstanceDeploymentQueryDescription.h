//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#pragma once

#include <cstdint>

namespace ServiceModel
{
    class SingleInstanceDeploymentQueryDescription : public Serialization::FabricSerializable
    {
        DENY_COPY(SingleInstanceDeploymentQueryDescription)

    public:
        SingleInstanceDeploymentQueryDescription();

        SingleInstanceDeploymentQueryDescription(std::wstring const & deploymentNameFilter);

        SingleInstanceDeploymentQueryDescription(std::uint32_t const deploymentTypeFilter);

        SingleInstanceDeploymentQueryDescription(
            std::uint32_t const deploymentTypeFilter,
            std::wstring && continuationToken,
            std::int64_t maxResults);

        __declspec(property(get=get_DeploymentNameFilter)) std::wstring const & DeploymentNameFilter;
        std::wstring const & get_DeploymentNameFilter() const { return deploymentNameFilter_; }

        __declspec(property(get=get_DeploymentTypeFilter)) std::uint32_t DeploymentTypeFilter;
        std::uint32_t get_DeploymentTypeFilter() const { return deploymentTypeFilter_; }

        __declspec(property(get=get_ContinuationToken)) std::wstring const & ContinuationToken;
        std::wstring const & get_ContinuationToken() const { return continuationToken_; }

        __declspec(property(get=get_MaxResults)) std::int64_t MaxResults;
        std::int64_t get_MaxResults() const { return maxResults_; }

    private:
        std::wstring deploymentNameFilter_;
        std::uint32_t deploymentTypeFilter_;
        std::wstring continuationToken_;
        std::int64_t maxResults_;
    };
}
