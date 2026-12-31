// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "ServiceModel/PublicApiList.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.common.json;
import opensf.fabrictypes;
import opensf.servicemodel.query;

using namespace Common;
using namespace ServiceModel;

PartitionLoadInformationQueryResult::PartitionLoadInformationQueryResult()
{
}

PartitionLoadInformationQueryResult::PartitionLoadInformationQueryResult(
    Common::Guid partitionId,
    std::vector<ServiceModel::LoadMetricReport> && primaryLoadMetricReports,
    std::vector<ServiceModel::LoadMetricReport> && secondaryLoadMetricReports)
    : partitionId_(partitionId)
    , primaryLoadMetricReports_(std::move(primaryLoadMetricReports))
    , secondaryLoadMetricReports_(std::move(secondaryLoadMetricReports))
{
}

PartitionLoadInformationQueryResult::PartitionLoadInformationQueryResult(PartitionLoadInformationQueryResult const & other) :
    partitionId_(other.partitionId_),
    primaryLoadMetricReports_(other.primaryLoadMetricReports_),
    secondaryLoadMetricReports_(other.secondaryLoadMetricReports_)
{
}

PartitionLoadInformationQueryResult::PartitionLoadInformationQueryResult(PartitionLoadInformationQueryResult && other) :
    partitionId_(std::move(other.partitionId_)),
    primaryLoadMetricReports_(std::move(other.primaryLoadMetricReports_)),
    secondaryLoadMetricReports_(std::move(other.secondaryLoadMetricReports_))
{
}

PartitionLoadInformationQueryResult const & PartitionLoadInformationQueryResult::operator = (PartitionLoadInformationQueryResult const & other)
{
    if (&other != this)
    {
        partitionId_ = other.partitionId_;
        primaryLoadMetricReports_ = other.primaryLoadMetricReports_;
        secondaryLoadMetricReports_ = other.secondaryLoadMetricReports_;
    }

    return *this;
}

PartitionLoadInformationQueryResult const & PartitionLoadInformationQueryResult::operator = (PartitionLoadInformationQueryResult && other)
{
    if (&other != this)
    {
        partitionId_ = std::move(other.partitionId_);
        primaryLoadMetricReports_ = std::move(other.primaryLoadMetricReports_);
        secondaryLoadMetricReports_ = std::move(other.secondaryLoadMetricReports_);
    }

    return *this;
}

void PartitionLoadInformationQueryResult::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_PARTITION_LOAD_INFORMATION & queryResult) const
{
    queryResult.PartitionId = partitionId_.AsGUID();

    auto primaryLoadsList = heap.AddItem<::FABRIC_LOAD_METRIC_REPORT_LIST>();
    ToPublicApiArray(heap, primaryLoadMetricReports_, primaryLoadsList->Count, primaryLoadsList->Items);

    auto secondaryLoadsList = heap.AddItem<::FABRIC_LOAD_METRIC_REPORT_LIST>();
    ToPublicApiArray(heap, secondaryLoadMetricReports_, secondaryLoadsList->Count, secondaryLoadsList->Items);

    queryResult.PrimaryLoadMetricReports = primaryLoadsList.GetRawPointer();
    queryResult.SecondaryLoadMetricReports = secondaryLoadsList.GetRawPointer();
}

ErrorCode PartitionLoadInformationQueryResult::FromPublicApi(/* [in] */ FABRIC_PARTITION_LOAD_INFORMATION const& queryResult)
{
    ErrorCode error = ErrorCode::Success();
    partitionId_ = Guid(queryResult.PartitionId);
    primaryLoadMetricReports_.clear();     
    secondaryLoadMetricReports_.clear();

    auto primaryLoadList = queryResult.PrimaryLoadMetricReports;
    auto loadItem =(FABRIC_LOAD_METRIC_REPORT*) primaryLoadList->Items;

    for(unsigned int i=0;i!=primaryLoadList->Count;++i)
    {
        LoadMetricReport load;
        load.FromPublicApi(*(loadItem+i));
        primaryLoadMetricReports_.push_back(load);
    }

    auto secondaryLoadList = queryResult.SecondaryLoadMetricReports;
    loadItem =(FABRIC_LOAD_METRIC_REPORT*) secondaryLoadList->Items;             

    for(unsigned int i=0;i!=secondaryLoadList->Count;++i)
    {
        LoadMetricReport load;
        load.FromPublicApi(*(loadItem+i));
        secondaryLoadMetricReports_.push_back(load);
    }

    return ErrorCode::Success();
}

void PartitionLoadInformationQueryResult::WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const
{
    w.Write(ToString());    
}

std::wstring PartitionLoadInformationQueryResult::ToString() const
{
    std::wstring objectString;
    auto error = opensf::serialize_json(const_cast<PartitionLoadInformationQueryResult&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return std::wstring();
    }

    return objectString;
}
