#pragma once

#include <memory>

namespace ServiceModel
{
    class ApplicationLoadInformationQueryResult;
    class ApplicationNameQueryResult;
    class ApplicationQueryDescription;
    class ApplicationQueryResult;
    class ApplicationTypeQueryDescription;
    class ApplicationTypeQueryResult;
    class ClusterLoadInformationQueryResult;
    class DeployedApplicationQueryDescription;
    class DeployedApplicationQueryResult;
    class DeployedCodePackageQueryResult;
    class DeployedServiceManifestQueryResult;
    class DeployedServiceReplicaDetailQueryResult;
    class DeployedServiceReplicaQueryResult;
    class DeployedServiceTypeQueryResult;
    class NodeLoadInformationQueryResult;
    class NodeQueryDescription;
    class NodeQueryResult;
    class PagingStatus;
    using PagingStatusUPtr = std::unique_ptr<PagingStatus>;
    class PartitionLoadInformationQueryResult;
    class ProvisionedFabricCodeVersionQueryResultItem;
    class ProvisionedFabricConfigVersionQueryResultItem;
    class QueryArgumentMap;
    class QueryResult;
    class ReplicaLoadInformationQueryResult;
    class ServiceGroupMemberQueryResult;
    class ServiceGroupMemberTypeQueryResult;
    class ServiceNameQueryResult;
    class ServicePartitionQueryResult;
    class ServiceQueryDescription;
    class ServiceQueryResult;
    class ServiceReplicaQueryResult;
    class ServiceTypeQueryResult;
    class UnplacedReplicaInformationQueryResult;
}

#include "api/definitions/IQueryClient.h"
