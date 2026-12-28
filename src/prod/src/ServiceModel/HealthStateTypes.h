#pragma once

#include "Common/EnumJsonSerializer.h"
#include "Common/FabricSerialization.h"
#include "Common/Global.h"
#include "Common/ISizeEstimator.h"
#include "Common/IntegerTypes.h"
#include "Common/JsonReaderHelper.h"
#include "Common/JsonWriter.h"
#include "Common/ScopedHeap.h"
#include "ServiceModel/Constants.h"
#include "ServiceModel/IPageContinuationToken.h"
#include "ServiceModel/federation/NodeId.h"

#include "ServiceModel/ApplicationAggregatedHealthState.h"
#include "ServiceModel/DeployedApplicationAggregatedHealthState.h"
#include "ServiceModel/ReplicaAggregatedHealthState.h"
#include "ServiceModel/PartitionAggregatedHealthState.h"
#include "ServiceModel/DeployedServicePackageAggregatedHealthState.h"
#include "ServiceModel/ServiceAggregatedHealthState.h"
#include "ServiceModel/NodeAggregatedHealthState.h"
#include "ServiceModel/HealthStateChunkList.h"
#include "ServiceModel/NodeHealthStateChunk.h"
#include "ServiceModel/NodeHealthStateChunkList.h"
#include "ServiceModel/ReplicaHealthStateChunk.h"
#include "ServiceModel/ReplicaHealthStateChunkList.h"
#include "ServiceModel/PartitionHealthStateChunk.h"
#include "ServiceModel/PartitionHealthStateChunkList.h"
#include "ServiceModel/ServiceHealthStateChunk.h"
#include "ServiceModel/ServiceHealthStateChunkList.h"
#include "ServiceModel/DeployedServicePackageHealthStateChunk.h"
#include "ServiceModel/DeployedServicePackageHealthStateChunkList.h"
#include "ServiceModel/DeployedApplicationHealthStateChunk.h"
#include "ServiceModel/DeployedApplicationHealthStateChunkList.h"
#include "ServiceModel/ApplicationHealthStateChunk.h"
#include "ServiceModel/ApplicationHealthStateChunkList.h"
#include "ServiceModel/ClusterHealthChunk.h"

// Entity health serializes these lists independently of the query result wrappers.
DEFINE_USER_ARRAY_UTILITY(ServiceModel::ApplicationAggregatedHealthState)
DEFINE_USER_ARRAY_UTILITY(ServiceModel::DeployedApplicationAggregatedHealthState)
DEFINE_USER_ARRAY_UTILITY(ServiceModel::DeployedServicePackageAggregatedHealthState)
DEFINE_USER_ARRAY_UTILITY(ServiceModel::NodeAggregatedHealthState)
DEFINE_USER_ARRAY_UTILITY(ServiceModel::PartitionAggregatedHealthState)
DEFINE_USER_ARRAY_UTILITY(ServiceModel::ReplicaAggregatedHealthState)
DEFINE_USER_ARRAY_UTILITY(ServiceModel::ServiceAggregatedHealthState)
