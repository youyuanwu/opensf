//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#pragma once

#include "Common/IntegerTypes.h"

namespace ServiceModel
{
    class SingleInstanceDeploymentQueryDescription : public Serialization::FabricSerializable
    {
        DENY_COPY(SingleInstanceDeploymentQueryDescription)

    public:
        SingleInstanceDeploymentQueryDescription();

        SingleInstanceDeploymentQueryDescription(std::wstring const & deploymentNameFilter);

        SingleInstanceDeploymentQueryDescription(uint32 const deploymentTypeFilter);

        SingleInstanceDeploymentQueryDescription(
            uint32 const deploymentTypeFilter,
            std::wstring && continuationToken,
            int64 maxResults);

        __declspec(property(get=get_DeploymentNameFilter)) std::wstring const & DeploymentNameFilter;
        std::wstring const & get_DeploymentNameFilter() const { return deploymentNameFilter_; }

        __declspec(property(get=get_DeploymentTypeFilter)) uint32 DeploymentTypeFilter;
        uint32 get_DeploymentTypeFilter() const { return deploymentTypeFilter_; }

        __declspec(property(get=get_ContinuationToken)) std::wstring const & ContinuationToken;
        std::wstring const & get_ContinuationToken() const { return continuationToken_; }

        __declspec(property(get=get_MaxResults)) int64 MaxResults;
        int64 get_MaxResults() const { return maxResults_; }

    private:
        std::wstring deploymentNameFilter_;
        uint32 deploymentTypeFilter_;
        std::wstring continuationToken_;
        int64 maxResults_;
    };
}
