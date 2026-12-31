//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

import std;
import opensf.servicemodel.queryresults;

using namespace Common;
using namespace ServiceModel;

SingleInstanceDeploymentQueryResult::SingleInstanceDeploymentQueryResult(
    std::wstring const & deploymentName,
    NamingUri const & applicationUri,
    SingleInstanceDeploymentStatus::Enum const status,
    std::wstring const & statusDetails)
    : deploymentName_(deploymentName)
    , applicationUri_(applicationUri)
    , status_(status)
    , statusDetails_(statusDetails)
{
}

SingleInstanceDeploymentQueryResult & SingleInstanceDeploymentQueryResult::operator=(
    SingleInstanceDeploymentQueryResult const & other)
{
    if (this != &other)
    {
        deploymentName_ = other.deploymentName_;
        applicationUri_ = other.applicationUri_;
        status_ = other.status_;
        statusDetails_ = other.statusDetails_;
    }
    return *this;
}

SingleInstanceDeploymentQueryResult & SingleInstanceDeploymentQueryResult::operator=(
    SingleInstanceDeploymentQueryResult && other)
{
    if (this != &other)
    {
        deploymentName_ = std::move(other.deploymentName_);
        applicationUri_ = std::move(other.applicationUri_);
        status_ = other.status_;
        statusDetails_ = std::move(other.statusDetails_);
    }
    return *this;
}

std::wstring SingleInstanceDeploymentQueryResult::CreateContinuationToken() const
{
    return deploymentName_;
}
