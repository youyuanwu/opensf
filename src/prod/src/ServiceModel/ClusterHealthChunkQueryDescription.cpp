// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"
#include "Common/StringLiteral.h"
#include "Common/TextWriter.h"
#include "ServiceModel/Query/QueryResourceProperties.h"

import std;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.servicemodel.health;

using namespace Common;
using namespace ServiceModel;

StringLiteral const TraceSource("ClusterHealthChunkQueryDescription");

ClusterHealthChunkQueryDescription::ClusterHealthChunkQueryDescription()
    : healthPolicy_()
    , applicationHealthPolicies_()
    , applicationFilters_()
    , nodeFilters_()
{
}

ClusterHealthChunkQueryDescription::~ClusterHealthChunkQueryDescription()
{
}

ErrorCode ClusterHealthChunkQueryDescription::FromPublicApi(FABRIC_CLUSTER_HEALTH_CHUNK_QUERY_DESCRIPTION const & publicClusterHealthChunkQueryDescription)
{
    // ClusterHealthPolicy
    if (publicClusterHealthChunkQueryDescription.ClusterHealthPolicy != nullptr)
    {
        ClusterHealthPolicy policy;
        auto error = policy.FromPublicApi(*publicClusterHealthChunkQueryDescription.ClusterHealthPolicy);
        if (!error.IsSuccess())
        {
            Trace.WriteInfo(TraceSource, "ClusterHealthPolicy::FromPublicApi error: {0}", error);
            return error;
        }

        healthPolicy_ = std::make_unique<ClusterHealthPolicy>(std::move(policy));
    }

    // ApplicationHealthPolicyMap
    if (publicClusterHealthChunkQueryDescription.ApplicationHealthPolicyMap != nullptr)
    {
        auto error = applicationHealthPolicies_.FromPublicApi(*publicClusterHealthChunkQueryDescription.ApplicationHealthPolicyMap);
        if (!error.IsSuccess())
        {
            Trace.WriteInfo(TraceSource, "ApplicationHealthPolicyMap::FromPublicApi error: {0}", error);
            return error;
        }
    }

    // ApplicationFilters
    {
        auto error = PublicApiHelper::FromPublicApiList<ApplicationHealthStateFilter, FABRIC_APPLICATION_HEALTH_STATE_FILTER_LIST>(publicClusterHealthChunkQueryDescription.ApplicationFilters, applicationFilters_);
        if (!error.IsSuccess())
        {
            Trace.WriteInfo(TraceSource, "ApplicationFilters::FromPublicApi error: {0}", error);
            return error;
        }
    }

    // NodeFilters
    {
        auto error = PublicApiHelper::FromPublicApiList<NodeHealthStateFilter, FABRIC_NODE_HEALTH_STATE_FILTER_LIST>(publicClusterHealthChunkQueryDescription.NodeFilters, nodeFilters_);
        if (!error.IsSuccess())
        {
            Trace.WriteInfo(TraceSource, "NodeFilters::FromPublicApi error: {0}", error);
            return error;
        }
    }

    return ValidateFilters();
}

Common::ErrorCode ClusterHealthChunkQueryDescription::ValidateNodeFilters(NodeHealthStateFilterList const & filters)
{
    if (!filters.empty())
    {
        std::unordered_set<std::wstring> keys;
        for (auto const & filter : filters)
        {
            auto insertResult = keys.insert(filter.NodeNameFilter);
            if (!insertResult.second)
            {
                // There is already a filter for the node name
                std::wstring msg;
                StringWriter writer(msg);
                writer.Write("{0}", HMResource::GetResources().DuplicateNodeFilters);
                if (filter.NodeNameFilter.empty())
                {
                    writer.Write(" global.");
                }
                else
                {
                    writer.Write(" NodeNameFilter: {0}.", filter.NodeNameFilter);
                }

                ErrorCode error(ErrorCodeValue::InvalidArgument, std::move(msg));
                Trace.WriteInfo(TraceSource, "ValidateFilters failed with {0} {1}", error, error.get_Message());
                return error;
            }
        }
    }

    return ErrorCode::Success();
}

Common::ErrorCode ClusterHealthChunkQueryDescription::ValidateApplicationFilters(ApplicationHealthStateFilterList const & filters)
{
    if (!filters.empty())
    {
        std::unordered_set<std::wstring> keys;
        for (auto const & filter : filters)
        {
            bool added;
            if (!filter.ApplicationNameFilter.empty())
            {
                added = keys.insert(filter.ApplicationNameFilter).second;
            }
            else
            {
                added = keys.insert(filter.ApplicationTypeNameFilter).second;
            }

            if (!added)
            {
                // There is already a filter for the application
                std::wstring msg;
                StringWriter writer(msg);
                writer.Write("{0}", HMResource::GetResources().DuplicateApplicationFilters);

                if (!filter.ApplicationNameFilter.empty())
                {
                    writer.Write(" ApplicationNameFilter: {0}.", filter.ApplicationNameFilter);
                }
                else if (!filter.ApplicationTypeNameFilter.empty())
                {
                    writer.Write(" ApplicationTypeNameFilter: {0}.", filter.ApplicationTypeNameFilter);
                }
                else
                {
                    writer.Write(" global.");
                }

                ErrorCode error(ErrorCodeValue::InvalidArgument, std::move(msg));
                Trace.WriteInfo(TraceSource, "ValidateFilters failed with {0} {1}", error, error.get_Message());
                return error;
            }

            // Check services filters
            auto error = ValidateServiceFilters(filter.ServiceFilters, filter.ApplicationNameFilter);
            if (!error.IsSuccess())
            {
                return error;
            }

            // Check deployed application filters
            error = ValidateDeployedApplicationFilters(filter.DeployedApplicationFilters, filter.ApplicationNameFilter);
            if (!error.IsSuccess())
            {
                return error;
            }
        }
    }

    return ErrorCode::Success();
}

Common::ErrorCode ClusterHealthChunkQueryDescription::ValidateServiceFilters(
    ServiceHealthStateFilterList const & filters, 
    std::wstring const & applicationNameFilter)
{
    if (!filters.empty())
    {
        std::unordered_set<std::wstring> keys;
        for (auto const & filter : filters)
        {
            auto insertResult = keys.insert(filter.ServiceNameFilter);
            if (!insertResult.second)
            {
                // There is already a filter for the service
                std::wstring msg;
                StringWriter writer(msg);
                writer.Write("{0}", HMResource::GetResources().DuplicateServiceFilters);

                if (applicationNameFilter.empty())
                {
                    writer.Write(" global,");
                }
                else
                {
                    writer.Write(" ApplicationNameFilter: {0},", applicationNameFilter);
                }

                if (filter.ServiceNameFilter.empty())
                {
                    writer.Write(" global.");
                }
                else
                {
                    writer.Write(" ServiceNameFilter: {0}.", filter.ServiceNameFilter);
                }

                ErrorCode error(ErrorCodeValue::InvalidArgument, std::move(msg));
                Trace.WriteInfo(TraceSource, "ValidateFilters failed with {0} {1}", error, error.get_Message());
                return error;
            }

            // Check partitions filter
            auto error = ValidatePartitionFilters(filter.PartitionFilters, applicationNameFilter, filter.ServiceNameFilter);
            if (!error.IsSuccess())
            {
                return error;
            }
        }
    }

    return ErrorCode::Success();
}

Common::ErrorCode ClusterHealthChunkQueryDescription::ValidatePartitionFilters(
    PartitionHealthStateFilterList const & filters,
    std::wstring const & applicationNameFilter,
    std::wstring const & serviceNameFilter)
{
    if (!filters.empty())
    {
        std::set<Guid> keys;
        for (auto const & filter : filters)
        {
            auto insertResult = keys.insert(filter.PartitionIdFilter);
            if (!insertResult.second)
            {
                // There is already a filter for the partition
                std::wstring msg;
                StringWriter writer(msg);
                writer.Write("{0}", HMResource::GetResources().DuplicatePartitionFilters);

                if (applicationNameFilter.empty())
                {
                    writer.Write(" global,");
                }
                else
                {
                    writer.Write(" ApplicationNameFilter: {0},", applicationNameFilter);
                }

                if (serviceNameFilter.empty())
                {
                    writer.Write(" global,");
                }
                else
                {
                    writer.Write(" ServiceNameFilter: {0},", serviceNameFilter);
                }

                if (filter.PartitionIdFilter == Guid::Empty())
                {
                    writer.Write(" global.");
                }
                else
                {
                    writer.Write(" PartitionIdFilter: {0}.", filter.PartitionIdFilter);
                }

                ErrorCode error(ErrorCodeValue::InvalidArgument, std::move(msg));
                Trace.WriteInfo(TraceSource, "ValidateFilters failed with {0} {1}", error, error.get_Message());
                return error;
            }

            // Check replica filters
            auto error = ValidateReplicaFilters(filter.ReplicaFilters, applicationNameFilter, serviceNameFilter, filter.PartitionIdFilter);
            if (!error.IsSuccess())
            {
                return error;
            }
        }
    }

    return ErrorCode::Success();
}

Common::ErrorCode ClusterHealthChunkQueryDescription::ValidateReplicaFilters(
    ReplicaHealthStateFilterList const & filters,
    std::wstring const & applicationNameFilter,
    std::wstring const & serviceNameFilter,
    Common::Guid const & partitionIdFilter)
{
    if (!filters.empty())
    {
        std::unordered_set<FABRIC_REPLICA_ID> keys;
        for (auto const & filter : filters)
        {
            auto insertResult = keys.insert(filter.ReplicaOrInstanceIdFilter);
            if (!insertResult.second)
            {
                // There is already a filter for the replica
                std::wstring msg;
                StringWriter writer(msg);
                writer.Write("{0}", HMResource::GetResources().DuplicateReplicaFilters);

                if (applicationNameFilter.empty())
                {
                    writer.Write(" global,");
                }
                else
                {
                    writer.Write(" ApplicationNameFilter: {0},", applicationNameFilter);
                }

                if (serviceNameFilter.empty())
                {
                    writer.Write(" global,");
                }
                else
                {
                    writer.Write(" ServiceNameFilter: {0},", serviceNameFilter);
                }

                if (partitionIdFilter == Guid::Empty())
                {
                    writer.Write(" global,");
                }
                else
                {
                    writer.Write(" PartitionIdFilter: {0},", partitionIdFilter);
                }

                if (filter.ReplicaOrInstanceIdFilter == opensf::invalid_replica_id)
                {
                    writer.Write(" global.");
                }
                else
                {
                    writer.Write(" ReplicaOrInstanceIdFilter: {0}.", filter.ReplicaOrInstanceIdFilter);
                }

                ErrorCode error(ErrorCodeValue::InvalidArgument, std::move(msg));
                Trace.WriteInfo(TraceSource, "ValidateFilters failed with {0} {1}", error, error.get_Message());
                return error;
            }
        }
    }

    return ErrorCode::Success();
}


Common::ErrorCode ClusterHealthChunkQueryDescription::ValidateDeployedApplicationFilters(
    DeployedApplicationHealthStateFilterList const & filters,
    std::wstring const & applicationNameFilter)
{
    if (!filters.empty())
    {
        std::unordered_set<std::wstring> keys;
        for (auto const & filter : filters)
        {
            auto insertResult = keys.insert(filter.NodeNameFilter);
            if (!insertResult.second)
            {
                // There is already a filter for the deployed application
                std::wstring msg;
                StringWriter writer(msg);
                writer.Write("{0}", HMResource::GetResources().DuplicateDeployedApplicationFilters);

                if (applicationNameFilter.empty())
                {
                    writer.Write(" global,");
                }
                else
                {
                    writer.Write(" ApplicationNameFilter: {0},", applicationNameFilter);
                }

                if (filter.NodeNameFilter.empty())
                {
                    writer.Write(" global.");
                }
                else
                {
                    writer.Write(" NodeNameFilter: {0}.", filter.NodeNameFilter);
                }

                ErrorCode error(ErrorCodeValue::InvalidArgument, std::move(msg));

                Trace.WriteInfo(TraceSource, "ValidateFilters failed with {0} {1}", error, error.get_Message());
                return error;
            }

            auto error = ValidateDeployedServicePackageFilters(filter.DeployedServicePackageFilters, applicationNameFilter, filter.NodeNameFilter);
            if (!error.IsSuccess())
            {
                return error;
            }
        }
    }

    return ErrorCode::Success();
}


Common::ErrorCode ClusterHealthChunkQueryDescription::ValidateDeployedServicePackageFilters(
    DeployedServicePackageHealthStateFilterList const & filters,
    std::wstring const & applicationNameFilter,
    std::wstring const & nodeNameFilter)
{
    if (!filters.empty())
    {
        std::unordered_set<std::wstring> keys;
        for (auto const & filter : filters)
        {
            auto insertResult = keys.insert(filter.ServiceManifestNameFilter);
            if (!insertResult.second)
            {
                // There is already a filter for the deployed service package
                std::wstring msg;
                StringWriter writer(msg);
                writer.Write("{0}", HMResource::GetResources().DuplicateDeployedServicePackageFilters);

                if (applicationNameFilter.empty())
                {
                    writer.Write(" global,");
                }
                else
                {
                    writer.Write(" ApplicationNameFilter: {0},", applicationNameFilter);
                }

                if (nodeNameFilter.empty())
                {
                    writer.Write(" global,");
                }
                else
                {
                    writer.Write(" NodeNameFilter: {0},", nodeNameFilter);
                }

                if (filter.ServiceManifestNameFilter.empty())
                {
                    writer.Write(" global.");
                }
                else
                {
                    writer.Write(" ServiceManifestNameFilter: {0}.", filter.ServiceManifestNameFilter);
                }

                ErrorCode error(ErrorCodeValue::InvalidArgument, std::move(msg));
                Trace.WriteInfo(TraceSource, "ValidateFilters failed with {0} {1}", error, error.get_Message());
                return error;
            }
        }
    }

    return ErrorCode::Success();
}

Common::ErrorCode ClusterHealthChunkQueryDescription::ValidateFilters() const
{
    auto error = ValidateNodeFilters(nodeFilters_);
    if (!error.IsSuccess())
    {
        return error;
    }

    error = ValidateApplicationFilters(applicationFilters_);
    return error;
}

void ClusterHealthChunkQueryDescription::MoveToQueryArguments(/* [in][out] */ QueryArgumentMap & argMap)
{
    if (healthPolicy_)
    {
        argMap.Insert(
            Query::QueryResourceProperties::Health::ClusterHealthPolicy,
            healthPolicy_->ToString());
    }

    if (!nodeFilters_.empty())
    {
        NodeHealthStateFilterListWrapper wrapper(std::move(nodeFilters_));
        argMap.Insert(
            Query::QueryResourceProperties::Health::NodeFilters,
            wrapper.ToJsonString());
    }

    if (!applicationFilters_.empty())
    {
        ApplicationHealthStateFilterListWrapper wrapper(std::move(applicationFilters_));
        argMap.Insert(
            Query::QueryResourceProperties::Health::ApplicationFilters,
            wrapper.ToJsonString());
    }

    if (!applicationHealthPolicies_.empty())
    {
        argMap.Insert(
            Query::QueryResourceProperties::Health::ApplicationHealthPolicyMap,
            applicationHealthPolicies_.ToString());
    }
}

std::wstring ClusterHealthChunkQueryDescription::ToJsonString() const
{
    std::wstring objectString;
    auto error = opensf::serialize_json(const_cast<ClusterHealthChunkQueryDescription&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return std::wstring();
    }

    return objectString;
}

ErrorCode ClusterHealthChunkQueryDescription::FromJsonString(
    std::wstring const & str,
    /* [in][out] */ ClusterHealthChunkQueryDescription & queryDescription)
{
    return opensf::deserialize_json(queryDescription, str);
}
