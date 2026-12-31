// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TextWriter.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.common.json;
import opensf.servicemodel.manifest;
import opensf.servicemodel.queryresults;

using namespace Common;
using namespace ServiceModel;

DeployServicePackageToNodeMessage::DeployServicePackageToNodeMessage()
    : serviceManifestName_(),
    applicationTypeName_(),
    applicationTypeVersion_(),
    nodeName_(),
    packageSharingPolicies_()
{
}

DeployServicePackageToNodeMessage::DeployServicePackageToNodeMessage(
    std::wstring const & serviceManifestName,
    std::wstring const & applicationTypeName,
    std::wstring const & applicationTypeVersion,
    std::wstring const & nodeName,
    std::vector<PackageSharingPair> const & packageSharingPolicies)
    : serviceManifestName_(serviceManifestName),
    applicationTypeName_(applicationTypeName),
    applicationTypeVersion_(applicationTypeVersion),
    nodeName_(nodeName),
    packageSharingPolicies_(packageSharingPolicies)
{
}

DeployServicePackageToNodeMessage::DeployServicePackageToNodeMessage(
    DeployServicePackageToNodeMessage && other) 
    : serviceManifestName_(std::move(other.serviceManifestName_)),
    applicationTypeName_(std::move(other.applicationTypeName_)),
    applicationTypeVersion_(std::move(other.applicationTypeVersion_)),
    nodeName_(std::move(other.nodeName_)),
    packageSharingPolicies_(std::move(other.packageSharingPolicies_))
{
}

DeployServicePackageToNodeMessage const & DeployServicePackageToNodeMessage::operator= (DeployServicePackageToNodeMessage && other)
{
    if(this != &other)
    {
        this->serviceManifestName_ = std::move(other.serviceManifestName_);
        this->applicationTypeName_ = std::move(other.applicationTypeName_);
        this->applicationTypeVersion_ = std::move(other.applicationTypeVersion_);
        this->nodeName_ = std::move(other.nodeName_);
        this->packageSharingPolicies_ = std::move(other.packageSharingPolicies_);
    }
    return *this;
}

ErrorCode DeployServicePackageToNodeMessage::GetSharingPoliciesFromRest(/* [out] */ std::wstring & result)
{

    ErrorCode error(ErrorCodeValue::Success);

    std::vector<PackageSharingPolicyQueryObject> policies;

    for (auto iter = packageSharingPolicies_.begin(); iter != packageSharingPolicies_.end(); ++iter)
    {
        ServicePackageSharingType::Enum packageSharingType;
        error = ServicePackageSharingType::FromPublic(
            (*iter).PackageSharingScope,
            packageSharingType);

        if (!error.IsSuccess()) { return error; }

        PackageSharingPolicyQueryObject policy((*iter).SharedPackageName, packageSharingType);
        policies.push_back(policy);
    }

    if (!policies.empty())
    {
        PackageSharingPolicyList policyList(policies);
        error = opensf::serialize_json(policyList, result);
        if (!error.IsSuccess())
        {
            return error;
        }
    }
    return error;

}

void DeployServicePackageToNodeMessage::WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const
{
    w.Write("DeployServicePackageToNodeMessage { ");
    w.Write("ServiceManifestName = {0}", this->serviceManifestName_);
    w.Write("ApplicationTypeName = {0}", this->applicationTypeName_);
    w.Write("NodeName = {0}", this->nodeName_);
    w.Write("PackageSharingPolicies { ");
    for (auto iter = packageSharingPolicies_.begin(); iter != packageSharingPolicies_.end(); ++iter)
    {
        w.Write("SharedPackageName = {0}", iter->SharedPackageName);
        w.Write("PackageSharingScope = {0}", (int)iter->PackageSharingScope);
    }
    w.Write("}");
    w.Write("}");
}
