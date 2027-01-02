// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/JsonUInt32.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.json;
import opensf.servicemodel.queryresults;

using namespace Common;
using namespace ServiceModel;

namespace ServiceModel
{
    struct SharingPolicyInput
    {
        std::wstring SharedPackageName;
        JsonUInt32Input PackageSharingScope;
    };

    struct SharingPolicyListInput
    {
        std::vector<SharingPolicyInput> PackageSharingPolicy;
    };
}

ErrorCode PackageSharingPolicyList::FromJsonString(std::wstring const & text)
{
    auto input = opensf::json::read_wire<SharingPolicyListInput>(text);
    if (!input) { return ErrorCodeValue::SerializationError; }

    std::vector<PackageSharingPolicyQueryObject> entries;
    entries.reserve(input->PackageSharingPolicy.size());
    for (auto & item : input->PackageSharingPolicy)
    {
        auto & entry = entries.emplace_back();
        if (!TryReadJsonUInt32(item.PackageSharingScope, entry.sharingScope_)) { return ErrorCodeValue::SerializationError; }
        entry.packageName_ = std::move(item.SharedPackageName);
    }
    packageSharingPolicies_.append_range(std::move(entries) | std::views::as_rvalue);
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
