// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.formatting;
import opensf.servicemodel.queryresults;

using namespace Common;
using namespace ServiceModel;

InternalProvisionedApplicationTypeQueryResult::InternalProvisionedApplicationTypeQueryResult()
    : appTypeName_(),
    serviceManifests_(),
    codePackages_(),
    configPackages_(),
    dataPackages_()
{
}

InternalProvisionedApplicationTypeQueryResult::InternalProvisionedApplicationTypeQueryResult(
    std::wstring const & appTypeName,
    std::vector<std::wstring> const & serviceManifests,
    std::vector<std::wstring> const & codePackages,
    std::vector<std::wstring> const & configPackages,
    std::vector<std::wstring> const & dataPackages)
    : appTypeName_(appTypeName), 
    serviceManifests_(serviceManifests),
    codePackages_(codePackages),
    configPackages_(configPackages),
    dataPackages_(dataPackages)

{
}

InternalProvisionedApplicationTypeQueryResult::InternalProvisionedApplicationTypeQueryResult(
    InternalProvisionedApplicationTypeQueryResult && other) 
    : appTypeName_(std::move(other.appTypeName_)),
    serviceManifests_(std::move(other.serviceManifests_)),
    codePackages_(std::move(other.codePackages_)),
    configPackages_(std::move(other.configPackages_)),
    dataPackages_(std::move(other.dataPackages_))

{
}

InternalProvisionedApplicationTypeQueryResult const & InternalProvisionedApplicationTypeQueryResult::operator=(InternalProvisionedApplicationTypeQueryResult && other)
{
    if(this != &other)
    {
        this->appTypeName_ = std::move(other.appTypeName_);
        this->serviceManifests_ = std::move(other.serviceManifests_);
        this->codePackages_ = std::move(other.codePackages_);
        this->configPackages_ = std::move(other.configPackages_);
        this->dataPackages_ = std::move(other.dataPackages_);
    }
    return *this;
}

void InternalProvisionedApplicationTypeQueryResult::WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const
{
    w.Write("ApplicationType Name = {0} ", appTypeName_);
}
