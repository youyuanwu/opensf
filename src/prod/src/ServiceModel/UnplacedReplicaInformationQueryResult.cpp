// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "Common/StringCollection.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.common.json;
import opensf.common.strings;
import opensf.fabrictypes.internal;
import opensf.servicemodel.manifest;
import opensf.servicemodel.query;

using namespace Common;
using namespace ServiceModel;

UnplacedReplicaInformationQueryResult::UnplacedReplicaInformationQueryResult()
{
}

UnplacedReplicaInformationQueryResult::UnplacedReplicaInformationQueryResult(
    std::wstring serviceName,
    Common::Guid partitionId,
    std::vector<std::wstring> && unplacedReplicaDetails)
    : serviceName_(std::move(serviceName))
    , partitionId_(partitionId)
    , unplacedReplicaDetails_(std::move(unplacedReplicaDetails))
{
}


UnplacedReplicaInformationQueryResult::UnplacedReplicaInformationQueryResult(UnplacedReplicaInformationQueryResult const & other) :
    serviceName_(other.serviceName_),
    partitionId_(other.partitionId_),
    unplacedReplicaDetails_(other.unplacedReplicaDetails_)
{
}

UnplacedReplicaInformationQueryResult::UnplacedReplicaInformationQueryResult(UnplacedReplicaInformationQueryResult && other) :
    serviceName_(std::move(other.serviceName_)),
    partitionId_(std::move(other.partitionId_)),
    unplacedReplicaDetails_(std::move(other.unplacedReplicaDetails_))
{
}

UnplacedReplicaInformationQueryResult const & UnplacedReplicaInformationQueryResult::operator = (UnplacedReplicaInformationQueryResult const & other)
{
    if (&other != this)
    {
        serviceName_ = other.serviceName_;
        partitionId_ = other.partitionId_;
        unplacedReplicaDetails_ = other.unplacedReplicaDetails_;
    }

    return *this;
}

UnplacedReplicaInformationQueryResult const & UnplacedReplicaInformationQueryResult::operator = (UnplacedReplicaInformationQueryResult && other)
{
    if (&other != this)
    {
        serviceName_ = std::move(other.serviceName_);
        partitionId_ = std::move(other.partitionId_);
        unplacedReplicaDetails_ = std::move(other.unplacedReplicaDetails_);
    }

    return *this;
}

void UnplacedReplicaInformationQueryResult::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_UNPLACED_REPLICA_INFORMATION & queryResult) const
{

    queryResult.ServiceName = heap.AddString(serviceName_);
    queryResult.PartitionId = partitionId_.AsGUID();

    auto reasonsList = heap.AddItem<FABRIC_STRING_LIST>();
    StringList::ToPublicAPI(heap, unplacedReplicaDetails_, reasonsList);
    queryResult.UnplacedReplicaReasons = reasonsList.GetRawPointer();


}

ErrorCode UnplacedReplicaInformationQueryResult::FromPublicApi(/* [in] */ FABRIC_UNPLACED_REPLICA_INFORMATION const& queryResult)
{
    ErrorCode error = ErrorCode::Success();
    serviceName_ = queryResult.ServiceName;
    partitionId_ = Guid(queryResult.PartitionId);
    unplacedReplicaDetails_.clear();

    auto unplacedReplicaInformation = queryResult.UnplacedReplicaReasons;
    auto reasonItem =(wchar_t const **) unplacedReplicaInformation->Items;

    for(unsigned int i=0;i!=unplacedReplicaInformation->Count;++i)
    {
        std::wstring reason;
        auto hr = StringUtility::LpcwstrToWstring((*(reasonItem+i)), false, reason);

        unplacedReplicaDetails_.push_back(reason);

        if (hr < 0)
        {
            return ErrorCode::FromHResult(hr);
        }
    }

    return ErrorCode::Success();
}

void UnplacedReplicaInformationQueryResult::WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const
{
    w.Write(ToString());
}

std::wstring UnplacedReplicaInformationQueryResult::ToString() const
{
    std::wstring objectString;
    auto error = opensf::serialize_json(const_cast<UnplacedReplicaInformationQueryResult&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return std::wstring();
    }

    return objectString;
}
