// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FormatHandler.h"
#include "Common/ScopedHeap.h"
#include "Common/StringLiteral.h"
#include "ServiceModel/PublicApiList.h"

import std;
import opensf.common.error;
import opensf.common.json;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.servicemodel.health;

using namespace Common;
using namespace ServiceModel;

StringLiteral const TraceSource("ClusterHealthPolicy");

ClusterHealthPolicy::ClusterHealthPolicy()
    : considerWarningAsError_(false)
    , maxPercentUnhealthyNodes_(0)
    , maxPercentUnhealthyApplications_(0)
    , applicationTypeMap_()
{
}

ClusterHealthPolicy::ClusterHealthPolicy(
    bool considerWarningAsError, 
    std::uint8_t maxPercentUnhealthyNodes,
    std::uint8_t maxPercentUnhealthyApplications)
    : considerWarningAsError_(considerWarningAsError)
    , maxPercentUnhealthyNodes_(maxPercentUnhealthyNodes)
    , maxPercentUnhealthyApplications_(maxPercentUnhealthyApplications)
    , applicationTypeMap_()
{
}

ClusterHealthPolicy::~ClusterHealthPolicy()
{
}

Common::ErrorCode ClusterHealthPolicy::AddApplicationTypeHealthPolicy(std::wstring && applicationTypeName, std::uint8_t maxPercentUnhealthyApplications)
{
    auto error = ParameterValidator::ValidatePercentValue(maxPercentUnhealthyApplications, Constants::MaxPercentUnhealthyApplications);
    if (!error.IsSuccess()) { return error; }

    if (applicationTypeName.empty())
    {
        return ErrorCode(ErrorCodeValue::InvalidArgument);
    }

    applicationTypeMap_.insert(std::make_pair(std::move(applicationTypeName), maxPercentUnhealthyApplications));
    return ErrorCode::Success();
}

bool ClusterHealthPolicy::operator == (ClusterHealthPolicy const & other) const
{
    bool equals = (this->considerWarningAsError_ == other.considerWarningAsError_);
    if (!equals) return equals;

    equals = (this->maxPercentUnhealthyNodes_ == other.maxPercentUnhealthyNodes_);
    if (!equals) return equals;

    equals = (this->maxPercentUnhealthyApplications_ == other.maxPercentUnhealthyApplications_);
    if (!equals) return equals;

    equals = (this->applicationTypeMap_.size() == other.applicationTypeMap_.size());
    if (!equals) return equals;

    for (auto it = applicationTypeMap_.begin(), itOther = other.applicationTypeMap_.begin(); it != applicationTypeMap_.end(); ++it, ++itOther)
    {
        equals = (it->first == itOther->first) && (it->second == itOther->second);
        if (!equals) return equals;
    }

    return equals;
}

bool ClusterHealthPolicy::operator != (ClusterHealthPolicy const & other) const
{
    return !(*this == other);
}

void ClusterHealthPolicy::WriteTo(TextWriter & w, FormatOptions const &) const
{
   w.Write("ClusterHealthPolicy = {0}", ToString());
}

std::wstring ClusterHealthPolicy::ToString() const
{
    std::wstring objectString;
    auto error = opensf::serialize_json(const_cast<ClusterHealthPolicy&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return std::wstring();
    }

    return objectString;
}

ErrorCode ClusterHealthPolicy::FromString(std::wstring const & clusterHealthPolicyStr, /* [out] */ ClusterHealthPolicy & clusterHealthPolicy)
{
    return opensf::deserialize_json(clusterHealthPolicy, clusterHealthPolicyStr);
}

ErrorCode ClusterHealthPolicy::FromPublicApi(FABRIC_CLUSTER_HEALTH_POLICY const & publicClusterHealthPolicy)
{
    if (publicClusterHealthPolicy.ConsiderWarningAsError)
    {
        this->considerWarningAsError_ = true;
    }
    else
    {
        this->considerWarningAsError_ = false;
    }

    auto error = ParameterValidator::ValidatePercentValue(publicClusterHealthPolicy.MaxPercentUnhealthyNodes, Constants::MaxPercentUnhealthyNodes);
    if (!error.IsSuccess()) { return error; }
    this->maxPercentUnhealthyNodes_ = publicClusterHealthPolicy.MaxPercentUnhealthyNodes;

    error = ParameterValidator::ValidatePercentValue(publicClusterHealthPolicy.MaxPercentUnhealthyApplications, Constants::MaxPercentUnhealthyApplications);
    if (!error.IsSuccess()) { return error; }
    this->maxPercentUnhealthyApplications_ = publicClusterHealthPolicy.MaxPercentUnhealthyApplications;

    if (publicClusterHealthPolicy.Reserved != nullptr)
    {
        auto ex1 = reinterpret_cast<FABRIC_CLUSTER_HEALTH_POLICY_EX1*>(publicClusterHealthPolicy.Reserved);
        if (ex1->ApplicationTypeHealthPolicyMap != nullptr)
        {
            for (std::size_t i = 0; i < ex1->ApplicationTypeHealthPolicyMap->Count; ++i)
            {
                FABRIC_APPLICATION_TYPE_HEALTH_POLICY_MAP_ITEM const & mapItem = ex1->ApplicationTypeHealthPolicyMap->Items[i];
                
                std::wstring applicationTypeName;
                auto hr = StringUtility::LpcwstrToWstring(mapItem.ApplicationTypeName, false, ParameterValidator::MinStringSize, ParameterValidator::MaxStringSize, applicationTypeName);
                if (hr < 0)
                {
                    error = ErrorCode::FromHResult(hr, wformatString("{0} {1}.", HMResource::GetResources().InvalidApplicationTypeHealthPolicyMapItem, i));
                    Trace.WriteInfo(TraceSource, "Error parsing item {0} from app policy map in FromPublicAPI: {1} {2}", i, error, error.get_Message());
                    return error;
                }

                error = ParameterValidator::ValidatePercentValue(mapItem.MaxPercentUnhealthyApplications, Constants::MaxPercentUnhealthyApplications);
                if (!error.IsSuccess()) { return error; }

                applicationTypeMap_.insert(std::make_pair(std::move(applicationTypeName), mapItem.MaxPercentUnhealthyApplications));
            }
        }
    }

    return error;
}

void ClusterHealthPolicy::ToPublicApi(
    /* [in] */ ScopedHeap & heap,
    /* [out] */ FABRIC_CLUSTER_HEALTH_POLICY & publicClusterHealthPolicy) const
{
    publicClusterHealthPolicy.ConsiderWarningAsError = this->considerWarningAsError_;
    publicClusterHealthPolicy.MaxPercentUnhealthyNodes = this->maxPercentUnhealthyNodes_;
    publicClusterHealthPolicy.MaxPercentUnhealthyApplications = this->maxPercentUnhealthyApplications_;

    auto ex1 = heap.AddItem<FABRIC_CLUSTER_HEALTH_POLICY_EX1>();
    publicClusterHealthPolicy.Reserved = ex1.GetRawPointer();

    auto publicAppTypePolicyMap = heap.AddItem<FABRIC_APPLICATION_TYPE_HEALTH_POLICY_MAP>();
    ex1->ApplicationTypeHealthPolicyMap = publicAppTypePolicyMap.GetRawPointer();
    publicAppTypePolicyMap->Count = CheckedPublicApiCount(applicationTypeMap_.size());

    if (!applicationTypeMap_.empty())
    {
        auto mapItems = heap.AddArray<FABRIC_APPLICATION_TYPE_HEALTH_POLICY_MAP_ITEM>(publicAppTypePolicyMap->Count);
        publicAppTypePolicyMap->Items = mapItems.data();

        std::size_t index = 0;
        for (auto it = applicationTypeMap_.begin(); it != applicationTypeMap_.end(); ++it, ++index)
        {
            mapItems[index].ApplicationTypeName = heap.AddString(it->first);
            mapItems[index].MaxPercentUnhealthyApplications = it->second;
        }
    }
    else
    {
        publicAppTypePolicyMap->Items = nullptr;
    }
}

bool ClusterHealthPolicy::TryValidate(/* [out] */ std::wstring & validationErrorMessage) const
{
    auto error = ParameterValidator::ValidatePercentValue(MaxPercentUnhealthyNodes, Constants::MaxPercentUnhealthyNodes);
    if (error.IsSuccess())
    {
        error = ParameterValidator::ValidatePercentValue(MaxPercentUnhealthyApplications, Constants::MaxPercentUnhealthyApplications);
    }

    if (error.IsSuccess())
    {
        for (auto it = applicationTypeMap_.begin(); it != applicationTypeMap_.end(); ++it)
        {
            error = ParameterValidator::ValidatePercentValue(MaxPercentUnhealthyApplications, Constants::MaxPercentUnhealthyApplications);
            if (!error.IsSuccess()) break;
        }
    }

    if (!error.IsSuccess())
    {
        validationErrorMessage = error.TakeMessage();
        return false;
    }

    return true;
}
