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

#include "GetServicePartitionReplicaListQuerySpecification.h"

using namespace Query;
using namespace Common;
using namespace ServiceModel;

std::vector<QuerySpecificationSPtr> GetServicePartitionReplicaListQuerySpecification::CreateSpecifications()
{
    std::vector<QuerySpecificationSPtr> resultSPtr;

    resultSPtr.push_back(std::make_shared<GetServicePartitionReplicaListQuerySpecification>(false));
    resultSPtr.push_back(std::make_shared<GetServicePartitionReplicaListQuerySpecification>(true));

    return std::move(resultSPtr);
}

GetServicePartitionReplicaListQuerySpecification::GetServicePartitionReplicaListQuerySpecification(
    bool FMMQuery)
    : AggregateHealthParallelQuerySpecificationBase<ServiceModel::ServiceReplicaQueryResult, std::int64_t>(
        Query::QueryNames::GetServicePartitionReplicaList,
        Query::QueryAddresses::GetGateway(),
        QueryArgument(Query::QueryResourceProperties::Partition::PartitionId),
        QueryArgument(Query::QueryResourceProperties::Replica::ReplicaId, false),
        QueryArgument(Query::QueryResourceProperties::Replica::InstanceId, false),
        QueryArgument(Query::QueryResourceProperties::Replica::ReplicaStatusFilter, static_cast<std::uint32_t>(FABRIC_QUERY_SERVICE_REPLICA_STATUS_FILTER_DEFAULT)),
        QueryArgument(Query::QueryResourceProperties::QueryMetadata::ContinuationToken, false))
{
    querySpecificationId_ = GetInternalSpecificationId(FMMQuery);

    ParallelQuerySpecifications.push_back(
        std::make_shared<QuerySpecification>(
        QueryNames::GetServicePartitionReplicaList,
        FMMQuery ? Query::QueryAddresses::GetFMM() : Query::QueryAddresses::GetFM(),
        QueryArgument(Query::QueryResourceProperties::Partition::PartitionId),
        QueryArgument(Query::QueryResourceProperties::Replica::ReplicaId, false),
        QueryArgument(Query::QueryResourceProperties::Replica::InstanceId, false),
        QueryArgument(Query::QueryResourceProperties::Replica::ReplicaStatusFilter, static_cast<std::uint32_t>(FABRIC_QUERY_SERVICE_REPLICA_STATUS_FILTER_DEFAULT)),
        QueryArgument(Query::QueryResourceProperties::QueryMetadata::ContinuationToken, false)));

    ParallelQuerySpecifications.push_back(
        std::make_shared<QuerySpecification>(
        QueryNames::GetAggregatedServicePartitionReplicaHealthList,
            Query::QueryAddresses::GetHM(),
            QueryArgument(Query::QueryResourceProperties::Partition::PartitionId),
            QueryArgument(Query::QueryResourceProperties::Replica::ReplicaId, false),
            QueryArgument(Query::QueryResourceProperties::Replica::InstanceId, false),
            QueryArgument(Query::QueryResourceProperties::Replica::ReplicaStatusFilter, static_cast<std::uint32_t>(FABRIC_QUERY_SERVICE_REPLICA_STATUS_FILTER_DEFAULT)),
            QueryArgument(Query::QueryResourceProperties::QueryMetadata::ContinuationToken, false)));
}

bool GetServicePartitionReplicaListQuerySpecification::ShouldSendToFMM(ServiceModel::QueryArgumentMap const & queryArgs)
{
    std::wstring partitionName;
    QueryAddressGenerator address = Query::QueryAddresses::GetFM();
    if (queryArgs.TryGetValue(QueryResourceProperties::Partition::PartitionId, partitionName))
    {
        if (partitionName == Reliability::Constants::FMServiceConsistencyUnitId.ToString())
        {
            return true;
        }
    }

    return false;
}

std::wstring GetServicePartitionReplicaListQuerySpecification::GetSpecificationId(QueryArgumentMap const& queryArgs)
{
    return GetInternalSpecificationId(ShouldSendToFMM(queryArgs));
}

std::wstring GetServicePartitionReplicaListQuerySpecification::GetInternalSpecificationId(bool sendToFMM)
{
    if (sendToFMM)
    {
        return MAKE_QUERY_SPEC_ID(QueryNames::ToString(QueryNames::GetServicePartitionReplicaList), L"/FMM");
    }

    return MAKE_QUERY_SPEC_ID(QueryNames::ToString(QueryNames::GetServicePartitionReplicaList), L"/FM");
}

bool GetServicePartitionReplicaListQuerySpecification::IsEntityInformationQuery(Query::QuerySpecificationSPtr const & querySpecification)
{
    return querySpecification->QueryName == QueryNames::GetServicePartitionReplicaList;
}

Common::ErrorCode GetServicePartitionReplicaListQuerySpecification::AddEntityKeyFromHealthResult(
    /* [in] */ ServiceModel::QueryResult & queryResult,
    /* [in][out] */ std::map<std::int64_t, FABRIC_HEALTH_STATE> & healthStateMap)
{
    std::vector<ReplicaAggregatedHealthState> healthQueryResult;
    auto error = queryResult.MoveList(healthQueryResult);
    if (!error.IsSuccess())
    {
        return error;
    }

    for (auto itHealthInfo = healthQueryResult.begin(); itHealthInfo != healthQueryResult.end(); ++itHealthInfo)
    {
        healthStateMap.insert(std::make_pair(itHealthInfo->ReplicaId, itHealthInfo->AggregatedHealthState));
    }

    return error;
}

std::int64_t GetServicePartitionReplicaListQuerySpecification::GetEntityKeyFromEntityResult(ServiceModel::ServiceReplicaQueryResult const & entityInformation)
{
    return entityInformation.Kind == FABRIC_SERVICE_KIND_STATEFUL ? entityInformation.ReplicaId : entityInformation.InstanceId;
}
