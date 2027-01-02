// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.common.json;
import opensf.servicemodel.queryresults;

using namespace Common;
using namespace ServiceModel;

ErrorCode PackageSharingPolicyList::FromJsonString(std::wstring const & text)
{
    PackageSharingPolicyList input;
    auto error = opensf::deserialize_json(input, text);
    if (!error.IsSuccess()) { return error; }
    packageSharingPolicies_.append_range(input.packageSharingPolicies_ | std::views::as_rvalue);
    return ErrorCode::Success();
}

PackageSharingPolicyList::PackageSharingPolicyList()
    : packageSharingPolicies_()
{
}

PackageSharingPolicyList::PackageSharingPolicyList(
    std::vector<PackageSharingPolicyQueryObject> const & packageSharingPolicies)
    : packageSharingPolicies_(packageSharingPolicies)
{
}

PackageSharingPolicyList::PackageSharingPolicyList(
    PackageSharingPolicyList && other) 
    : packageSharingPolicies_(std::move(other.packageSharingPolicies_))
{
}

PackageSharingPolicyList const & PackageSharingPolicyList::operator= (PackageSharingPolicyList && other)
{
    if(this != &other)
    {
        this->packageSharingPolicies_ = std::move(other.packageSharingPolicies_);
    }
    return *this;
}

void PackageSharingPolicyList::WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const
{
    w.Write("PackageSharingPolicyList { ");
    for(auto iter = packageSharingPolicies_.begin(); iter != packageSharingPolicies_.end(); iter++)
    {
        w.Write("PackageSharingPolicy = {0}", *iter);
    }
    w.Write("}");
}
