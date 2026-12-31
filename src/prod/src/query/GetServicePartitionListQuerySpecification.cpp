// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"
#include "Common/macro.h"
#include "ServiceModel/Query/QueryNames.h"
#include "ServiceModel/Query/QueryResourceProperties.h"
#include "QuerySpecificationId.h"

import std;
import opensf.fabrictypes;
import opensf.common.tracing;
import opensf.query.specifications;

#include "GetServicePartitionListQuerySpecification.h"

using namespace Query;
using namespace Common;
using namespace ServiceModel;

std::vector<QuerySpecificationSPtr> GetServicePartitionListQuerySpecification::CreateSpecifications()
{
    std::vector<QuerySpecificationSPtr> resultSPtr;

    resultSPtr.push_back(std::make_shared<GetServicePartitionListQuerySpecification>(false));
    resultSPtr.push_back(std::make_shared<GetServicePartitionListQuerySpecification>(true));

    return std::move(resultSPtr);
}

GetServicePartitionListQuerySpecification::GetServicePartitionListQuerySpecification(
    bool FMMQuery)
    : AggregateHealthParallelQuerySpecificationBase<ServiceModel::ServicePartitionQueryResult, Common::Guid>(
        Query::QueryNames::GetServicePartitionList,
        Query::QueryAddresses::GetGateway(),
        QueryArgument(Query::QueryResourceProperties::Service::ServiceName, false),
        QueryArgument(Query::QueryResourceProperties::Partition::PartitionId, false),
        QueryArgument(Query::QueryResourceProperties::QueryMetadata::ContinuationToken, false))
{
    // TODO: Set the query iD
    querySpecificationId_ = GetInternalSpecificationId(FMMQuery);

    ParallelQuerySpecifications.push_back(
        std::make_shared<QuerySpecification>(
        QueryNames::GetServicePartitionList,
        FMMQuery ? Query::QueryAddresses::GetFMM():Query::QueryAddresses::GetFM(),
        QueryArgument(Query::QueryResourceProperties::Service::ServiceName, false),
        QueryArgument(Query::QueryResourceProperties::Partition::PartitionId, false),
        QueryArgument(Query::QueryResourceProperties::QueryMetadata::ContinuationToken, false)));

    ParallelQuerySpecifications.push_back(
        std::make_shared<QuerySpecification>(
            QueryNames::GetAggregatedServicePartitionHealthList,
            Query::QueryAddresses::GetHM(),
            QueryArgument(Query::QueryResourceProperties::Service::ServiceName, false),
            QueryArgument(Query::QueryResourceProperties::Partition::PartitionId, false),
            QueryArgument(Query::QueryResourceProperties::QueryMetadata::ContinuationToken, false)));
}

bool GetServicePartitionListQuerySpecification::ShouldSendToFMM(ServiceModel::QueryArgumentMap const & queryArgs)
{
    std::wstring serviceName;
    std::wstring partitionId;
    if (queryArgs.TryGetValue(QueryResourceProperties::Service::ServiceName, serviceName))
    {
        if (serviceName == SystemServiceApplicationNameHelper::PublicFMServiceName)
        {
            return true;
        }
    }
    if (queryArgs.TryGetValue(QueryResourceProperties::Partition::PartitionId, partitionId))
    {
        Guid partitionIdGuid(partitionId);
        if (partitionIdGuid == ServiceModel::Constants::FMServiceGuid)
        {
            return true;
        }
    }

    return false;
}

bool GetServicePartitionListQuerySpecification::IsEntityInformationQuery(Query::QuerySpecificationSPtr const & querySpecification)
{
    return querySpecification->QueryName == QueryNames::GetServicePartitionList;
}

std::wstring GetServicePartitionListQuerySpecification::GetSpecificationId(QueryArgumentMap const& queryArgs)
{
    return GetInternalSpecificationId(ShouldSendToFMM(queryArgs));
}

std::wstring GetServicePartitionListQuerySpecification::GetInternalSpecificationId(bool sendToFMM)
{
    if (sendToFMM)
    {
        return MAKE_QUERY_SPEC_ID(QueryNames::ToString(QueryNames::GetServicePartitionList), L"/FMM");
    }

    return MAKE_QUERY_SPEC_ID(QueryNames::ToString(QueryNames::GetServicePartitionList), L"/FM");
}

Common::ErrorCode GetServicePartitionListQuerySpecification::AddEntityKeyFromHealthResult(
    /* [in] */ ServiceModel::QueryResult & queryResult,
    /* [in][out] */ std::map<Common::Guid, FABRIC_HEALTH_STATE> & healthStateMap)
{
    std::vector<PartitionAggregatedHealthState> healthQueryResult;
    auto error = queryResult.MoveList(healthQueryResult);
    if (!error.IsSuccess())
    {
        return error;
    }

    for (auto itHealthInfo = healthQueryResult.begin(); itHealthInfo != healthQueryResult.end(); ++itHealthInfo)
    {
        healthStateMap.insert(std::make_pair(itHealthInfo->PartitionId, itHealthInfo->AggregatedHealthState));
    }

    return error;
}

Common::Guid GetServicePartitionListQuerySpecification::GetEntityKeyFromEntityResult(ServiceModel::ServicePartitionQueryResult const & entityInformation)
{
    return entityInformation.PartitionId;
}
