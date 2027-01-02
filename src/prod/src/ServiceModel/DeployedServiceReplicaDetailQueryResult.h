// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class DeployedServiceReplicaDetailQueryResult
        : public Serialization::FabricSerializable
    {
        DEFAULT_COPY_CONSTRUCTOR(DeployedServiceReplicaDetailQueryResult)
    
    public:
        DeployedServiceReplicaDetailQueryResult();

        // Stateless
        DeployedServiceReplicaDetailQueryResult(
            std::wstring const & serviceName,
            Common::Guid const & partitionId,
            std::int64_t instanceId,
            FABRIC_QUERY_SERVICE_OPERATION_NAME currentServiceOperation,
            Common::DateTime currentServiceOperationStartTime,
            std::vector<ServiceModel::LoadMetricReport> && reportedLoad);

        // Stateful
        DeployedServiceReplicaDetailQueryResult(
            std::wstring const & serviceName,
            Common::Guid const & partitionId,
            std::int64_t replicaId,
            FABRIC_QUERY_SERVICE_OPERATION_NAME currentServiceOperation,
            Common::DateTime currentServiceOperationStartTime,
            FABRIC_QUERY_REPLICATOR_OPERATION_NAME currentReplicatorOperation,
            FABRIC_SERVICE_PARTITION_ACCESS_STATUS readStatus,
            FABRIC_SERVICE_PARTITION_ACCESS_STATUS writeStatus,
            std::vector<ServiceModel::LoadMetricReport> && reportedLoad);

        DeployedServiceReplicaDetailQueryResult(DeployedServiceReplicaDetailQueryResult && other) = default;
        DeployedServiceReplicaDetailQueryResult & operator=(DeployedServiceReplicaDetailQueryResult&& other) = default;

        __declspec(property(get=get_IsInvalid)) bool IsInvalid;
        bool get_IsInvalid() const { return kind_ == FABRIC_SERVICE_KIND_INVALID; }

        __declspec(property(get = get_ReplicaStatusQueryResult)) ReplicaStatusQueryResultSPtr const & ReplicaStatusQueryResult;
        ReplicaStatusQueryResultSPtr const & get_ReplicaStatusQueryResult() const { return replicaStatus_; }

        __declspec(property(get = get_DeployedServiceReplicaQueryResult)) DeployedServiceReplicaQueryResultSPtr DeployedServiceReplicaQueryResult;
        DeployedServiceReplicaQueryResultSPtr get_DeployedServiceReplicaQueryResult() const { return deployedServiceReplicaQueryResult_; }

        void SetDeployedServiceReplicaQueryResult(ServiceModel::DeployedServiceReplicaQueryResultSPtr && result);

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_DEPLOYED_SERVICE_REPLICA_DETAIL_QUERY_RESULT_ITEM & publicResult);

        void SetReplicatorStatusQueryResult(ReplicatorStatusQueryResultSPtr && result);
        void SetReplicaStatusQueryResult(ReplicaStatusQueryResultSPtr && result);

        void WriteTo(Common::TextWriter &, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        FABRIC_FIELDS_14(
            kind_, 
            serviceName_, 
            partitionId_, 
            replicaId_, 
            instanceId_, 
            currentServiceOperation_, 
            currentServiceOperationStartTime_, 
            currentReplicatorOperation_, 
            reportedLoad_, 
            readStatus_, 
            writeStatus_, 
            replicatorStatus_, 
            replicaStatus_,
            deployedServiceReplicaQueryResult_)

    private:
        FABRIC_SERVICE_KIND kind_;

        std::wstring serviceName_;
        Common::Guid partitionId_;

        FABRIC_QUERY_SERVICE_OPERATION_NAME currentServiceOperation_;
        Common::DateTime currentServiceOperationStartTime_;

        std::vector<ServiceModel::LoadMetricReport> reportedLoad_;

        std::int64_t instanceId_;

        std::int64_t replicaId_;

        FABRIC_QUERY_REPLICATOR_OPERATION_NAME currentReplicatorOperation_;

        FABRIC_SERVICE_PARTITION_ACCESS_STATUS readStatus_;
        FABRIC_SERVICE_PARTITION_ACCESS_STATUS writeStatus_;

        ReplicatorStatusQueryResultSPtr replicatorStatus_;
        ReplicaStatusQueryResultSPtr replicaStatus_;

        DeployedServiceReplicaQueryResultSPtr deployedServiceReplicaQueryResult_;

        static constexpr auto isStateless = [](auto const & model) { return model.kind_ == FABRIC_SERVICE_KIND_STATELESS; };
        static constexpr auto isStateful = [](auto const & model) { return model.kind_ == FABRIC_SERVICE_KIND_STATEFUL; };

    public:
        static constexpr auto json_fields = std::tuple{
            "ServiceKind", Common::JsonWireMember<&DeployedServiceReplicaDetailQueryResult::kind_>{},
            "ServiceName", &DeployedServiceReplicaDetailQueryResult::serviceName_,
            "PartitionId", Common::JsonWireMember<&DeployedServiceReplicaDetailQueryResult::partitionId_>{},
            "CurrentServiceOperation", Common::JsonWireMember<&DeployedServiceReplicaDetailQueryResult::currentServiceOperation_>{},
            "CurrentServiceOperationStartTimeUtc", Common::JsonWireMember<&DeployedServiceReplicaDetailQueryResult::currentServiceOperationStartTime_>{},
            "ReportedLoad", &DeployedServiceReplicaDetailQueryResult::reportedLoad_,
            "InstanceId", Common::JsonConditionalMember<&DeployedServiceReplicaDetailQueryResult::instanceId_, isStateless>{},
            "ReplicaId", Common::JsonConditionalMember<&DeployedServiceReplicaDetailQueryResult::replicaId_, isStateful>{},
            "CurrentReplicatorOperation", Common::JsonConditionalMember<&DeployedServiceReplicaDetailQueryResult::currentReplicatorOperation_, isStateful>{},
            "ReadStatus", Common::JsonConditionalMember<&DeployedServiceReplicaDetailQueryResult::readStatus_, isStateful>{},
            "WriteStatus", Common::JsonConditionalMember<&DeployedServiceReplicaDetailQueryResult::writeStatus_, isStateful>{},
            "ReplicatorStatus", Common::JsonConditionalMember<&DeployedServiceReplicaDetailQueryResult::replicatorStatus_,
                [](auto const & model) { return model.replicatorStatus_ != nullptr; }>{},
            "ReplicaStatus", Common::JsonConditionalMember<&DeployedServiceReplicaDetailQueryResult::replicaStatus_,
                [](auto const & model) { return model.replicaStatus_ != nullptr; }>{},
            "DeployedServiceReplica", Common::JsonConditionalMember<&DeployedServiceReplicaDetailQueryResult::deployedServiceReplicaQueryResult_,
                [](auto const & model) { return isStateful(model) && model.deployedServiceReplicaQueryResult_; }>{},
            "DeployedServiceReplicaInstance", Common::JsonConditionalMember<&DeployedServiceReplicaDetailQueryResult::deployedServiceReplicaQueryResult_,
                [](auto const & model) { return isStateless(model) && model.deployedServiceReplicaQueryResult_; }>{}};
    };
}
