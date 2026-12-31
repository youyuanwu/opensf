//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#include "SpecificationTypes.h"
#include "ServiceModel/ContainerGroupDeploymentUtility.h"
#include "ServiceModel/FailoverQueryResultHelpers.h"
#include "GetContainerCodePackageLogsQuerySpecification.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Transport;
using namespace ServiceModel;
using namespace Query;

StringLiteral const TraceType("GetContainerCodePackageLogsQuerySpecification");

GetContainerCodePackageLogsQuerySpecification::GetContainerCodePackageLogsQuerySpecification()
    : SequentialQuerySpecification(
        QueryNames::GetContainerCodePackageLogs,
        QueryAddresses::GetGateway(),
        QueryArgument(QueryResourceProperties::Application::ApplicationName, true),
        QueryArgument(QueryResourceProperties::Service::ServiceName, true),
        QueryArgument(QueryResourceProperties::Replica::ReplicaId, true),
        QueryArgument(QueryResourceProperties::CodePackage::CodePackageName, true),
        QueryArgument(Query::QueryResourceProperties::ContainerInfo::InfoArgsFilter, false))
{
}

ErrorCode GetContainerCodePackageLogsQuerySpecification::GetNext(
    QuerySpecificationSPtr const & previousQuerySpecification,
    std::unordered_map<QueryNames::Enum, QueryResult> & queryResults,
    QueryArgumentMap & queryArgs,
    QuerySpecificationSPtr & nextQuery,
    Transport::MessageUPtr & replyMessage)
{
    switch (previousQuerySpecification->QueryName)
    {
        case QueryNames::GetContainerCodePackageLogs:
        {
            nextQuery = QuerySpecificationStore::Get().GetSpecification(QueryNames::GetServicePartitionList, queryArgs);
            break;
        }
        case QueryNames::GetServicePartitionList:
        {
            std::vector<ServicePartitionQueryResult> previousQueryList;
            auto error = queryResults[previousQuerySpecification->QueryName].MoveList<ServicePartitionQueryResult>(previousQueryList);
            if (!error.IsSuccess())
            {
                return error;
            }

            if (previousQueryList.empty())
            {
                return ErrorCodeValue::PartitionNotFound;
            }

            std::wstring replicaName;
            queryArgs.TryGetValue(QueryResourceProperties::Replica::ReplicaId, replicaName);

            std::wstring partitionId;
            for (auto const &partitionResult : previousQueryList)
            {
                if (partitionResult.PartitionInformation.PartitionName.empty() ||
                    partitionResult.PartitionInformation.PartitionName != replicaName)
                {
                    continue;
                }

                partitionId = partitionResult.PartitionInformation.PartitionId.ToString();
            }

            if (partitionId.empty())
            {
                return ErrorCodeValue::NameNotFound;
            }

            WriteInfo(
                TraceType,
                "Starting get service partition query for partition {0}",
                partitionId);

            QueryArgumentMap argsMap;
            argsMap.Insert(
                QueryResourceProperties::Partition::PartitionId,
                partitionId);

            queryArgs = std::move(argsMap);
            nextQuery = QuerySpecificationStore::Get().GetSpecification(QueryNames::GetServicePartitionReplicaList, queryArgs);
            break;
        }
        case QueryNames::GetServicePartitionReplicaList:
        {
            queryArgs.Insert(
                QueryResourceProperties::ContainerInfo::InfoTypeFilter,
                StringUtility::ToWString(ContainerInfoType::Enum::Logs));

            std::vector<ServiceReplicaQueryResult> previousQueryList;
            auto error = queryResults[previousQuerySpecification->QueryName].MoveList<ServiceReplicaQueryResult>(previousQueryList);
            if (!error.IsSuccess())
            {
                return error;
            }

            if (previousQueryList.empty())
            {
                return ErrorCodeValue::ReplicaDoesNotExist;
            }

            std::wstring applicationNameUri;
            queryArgs.TryGetValue(QueryResourceProperties::Application::ApplicationName, applicationNameUri);

            std::wstring serviceNameUri;
            queryArgs.TryGetValue(QueryResourceProperties::Service::ServiceName, serviceNameUri);

            auto serviceManifestName = ContainerGroupDeploymentUtility::GetServiceManifestName(GetRelativeServiceName(applicationNameUri, serviceNameUri));

            queryArgs.Insert(
                QueryResourceProperties::ServiceType::ServiceManifestName,
                serviceManifestName);

            auto targetNodeName = (*previousQueryList.begin()).NodeName;
            if (previousQueryList.size() > 1) // More than one replica found in the partition, pick the primary for now.
            {
                for(auto const &replicaQueryResult : previousQueryList)
                {
                    if (replicaQueryResult.ReplicaRole == FABRIC_REPLICA_ROLE_PRIMARY)
                    {
                        targetNodeName = replicaQueryResult.NodeName;
                        break;
                    }
                }
            }

            queryArgs.Insert(
                QueryResourceProperties::Node::Name,
                targetNodeName);

            nextQuery = QuerySpecificationStore::Get().GetSpecification(QueryNames::GetContainerInfoDeployedOnNode, queryArgs);
            break;
        }
        case QueryNames::GetContainerInfoDeployedOnNode:
        {
            replyMessage = std::make_unique<Transport::Message>(queryResults[previousQuerySpecification->QueryName]);
            return ErrorCodeValue::EnumerationCompleted;
        }
        default:
        {
            replyMessage = QueryMessage::GetQueryFailure(QueryResult(ErrorCodeValue::InvalidArgument));
            return ErrorCodeValue::InvalidArgument;
        }
    }

    replyMessage = QueryMessage::GetQueryReply(QueryResult(ErrorCodeValue::Success));
    return ErrorCodeValue::Success;
}


std::wstring GetContainerCodePackageLogsQuerySpecification::GetRelativeServiceName(std::wstring const & appName, std::wstring const & absoluteServiceName)
{
    std::wstring serviceName(absoluteServiceName);

    StringUtility::Replace<std::wstring>(serviceName, appName, L"");
    StringUtility::Trim<std::wstring>(serviceName, L"/");

    return serviceName;
}

