// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class DeployedServiceReplicaQueryResult
        : public Serialization::FabricSerializable
    {
    public:
        DeployedServiceReplicaQueryResult();
        DeployedServiceReplicaQueryResult(
            std::wstring const & serviceName,
            std::wstring const & serviceTypeName,
            std::wstring const & serviceManifestName,
            std::shared_ptr<std::wstring> const & servicePackageActivationIdFilterSPtr,
            std::wstring const & codePackageName,
            Common::Guid const & partitionId,
            std::int64_t replicaId,
            FABRIC_REPLICA_ROLE replicaRole, 
            FABRIC_QUERY_SERVICE_REPLICA_STATUS replicaStatus,
            std::wstring const & address,
            std::int64_t const & hostProcessId,
            ReconfigurationInformation const & reconfigurationInformation);

        DeployedServiceReplicaQueryResult(
            std::wstring const & serviceName,
            std::wstring const & serviceTypeName,
            std::wstring const & serviceManifestName,
            std::shared_ptr<std::wstring> const & servicePackageActivationIdFilterSPtr,
            std::wstring const & codePackageName,
            Common::Guid const & partitionId,
            std::int64_t instanceId,
            FABRIC_QUERY_SERVICE_REPLICA_STATUS replicaStatus,
            std::wstring const & address,
            std::int64_t hostProcessId);

        __declspec(property(get=get_ServiceName)) std::wstring const & ServiceName;
        std::wstring const & get_ServiceName() const { return serviceName_; }

        __declspec(property(get=get_ServiceTypeName)) std::wstring const & ServiceTypeName;
        std::wstring const & get_ServiceTypeName() const { return serviceTypeName_; }

        __declspec(property(get=get_ServiceManifestVersion)) std::wstring const & ServiceManifestVersion;
        std::wstring const & get_ServiceManifestVersion() const { return serviceManifestVersion_; }

        __declspec(property(get=get_ServiceManifestName)) std::wstring const & ServiceManifestName;
        std::wstring const & get_ServiceManifestName() const { return serviceManifestName_; }

        __declspec(property(get = get_ServicePackageActivationIdSPtr)) std::shared_ptr<std::wstring> const & servicePackageActivationIdFilterSPtr;
        std::shared_ptr<std::wstring> const & get_ServicePackageActivationIdSPtr() const { return servicePackageActivationIdFilterSPtr_; }

        __declspec(property(get=get_CodePackageName)) std::wstring const & CodePackageName;
        std::wstring const & get_CodePackageName() const { return codePackageName_; }

        __declspec(property(get=get_InstanceId)) std::int64_t InstanceId;
        std::int64_t get_InstanceId() const { return instanceId_; }

        __declspec(property(get=get_ReplicaId)) std::int64_t ReplicaId;
        std::int64_t get_ReplicaId() const { return replicaId_; }

        __declspec(property(get=get_PartitionId)) Common::Guid PartitionId;
        Common::Guid get_PartitionId() const { return partitionId_; }

        __declspec(property(get=get_ReplicaStatus)) FABRIC_QUERY_SERVICE_REPLICA_STATUS ReplicaStatus;
        FABRIC_QUERY_SERVICE_REPLICA_STATUS get_ReplicaStatus() const { return replicaStatus_; }

        __declspec(property(get=get_Address)) std::wstring const & Address;
        std::wstring const & get_Address() const { return address_; }

        __declspec(property(get=get_ReplicaRole)) FABRIC_REPLICA_ROLE ReplicaRole;
        FABRIC_REPLICA_ROLE get_ReplicaRole() const { return replicaRole_; }

        __declspec(property(get = get_HostProcessId)) std::int64_t HostProcessId;
        std::int64_t get_HostProcessId() const { return hostProcessId_; }

        __declspec(property(get = get_ReconfigurationInformation)) ReconfigurationInformation ReconfigInformation;
        ReconfigurationInformation get_ReconfigurationInformation() const { return reconfigurationInformation_; }

        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_DEPLOYED_SERVICE_REPLICA_QUERY_RESULT_ITEM & publicDeployedServiceManifestQueryResult) const ;

        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_DEPLOYED_STATEFUL_SERVICE_REPLICA_QUERY_RESULT_ITEM & publicDeployedStatefulServiceManifestQueryResult) const;

        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_DEPLOYED_STATELESS_SERVICE_INSTANCE_QUERY_RESULT_ITEM & publicDeployedStatelessServiceManifestQueryResult) const;

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_DEPLOYED_SERVICE_REPLICA_QUERY_RESULT_ITEM const & publicDeployedServiceManifestQueryResult);

        FABRIC_FIELDS_15(
            serviceResultKind_,
            serviceName_,
            serviceTypeName_,
            serviceManifestVersion_,
            codePackageName_,
            partitionId_,
            replicaId_,
            instanceId_,
            replicaRole_,
            replicaStatus_,
            address_,
            serviceManifestName_,
            servicePackageActivationIdFilterSPtr_,
            hostProcessId_,
            reconfigurationInformation_);

    private:
        FABRIC_SERVICE_KIND serviceResultKind_;

        std::wstring serviceName_;
        std::wstring serviceTypeName_;
        std::wstring serviceManifestVersion_;
        std::wstring codePackageName_;
        Common::Guid partitionId_;
        std::int64_t replicaId_;
        std::int64_t instanceId_;
        FABRIC_REPLICA_ROLE replicaRole_; 
        FABRIC_QUERY_SERVICE_REPLICA_STATUS replicaStatus_;
        std::wstring address_;
        std::wstring serviceManifestName_;
        std::shared_ptr<std::wstring> servicePackageActivationIdFilterSPtr_;
        std::int64_t hostProcessId_;
        ReconfigurationInformation reconfigurationInformation_;

        static constexpr auto isStateful = [](auto const & model) { return model.serviceResultKind_ == FABRIC_SERVICE_KIND_STATEFUL; };
        static constexpr auto isStateless = [](auto const & model) { return model.serviceResultKind_ == FABRIC_SERVICE_KIND_STATELESS; };

    public:
        static constexpr auto json_fields = std::tuple{
            "ServiceKind", Common::JsonWireMember<&DeployedServiceReplicaQueryResult::serviceResultKind_>{},
            "ServiceName", &DeployedServiceReplicaQueryResult::serviceName_,
            "ServiceTypeName", &DeployedServiceReplicaQueryResult::serviceTypeName_,
            "ServiceManifestVersion", &DeployedServiceReplicaQueryResult::serviceManifestVersion_,
            "ServiceManifestName", &DeployedServiceReplicaQueryResult::serviceManifestName_,
            "CodePackageName", &DeployedServiceReplicaQueryResult::codePackageName_,
            "PartitionId", Common::JsonWireMember<&DeployedServiceReplicaQueryResult::partitionId_>{},
            "ReplicaId", Common::JsonConditionalMember<&DeployedServiceReplicaQueryResult::replicaId_, isStateful>{},
            "ReplicaRole", Common::JsonConditionalMember<&DeployedServiceReplicaQueryResult::replicaRole_, isStateful>{},
            "InstanceId", Common::JsonConditionalMember<&DeployedServiceReplicaQueryResult::instanceId_, isStateless>{},
            "ReplicaStatus", Common::JsonWireMember<&DeployedServiceReplicaQueryResult::replicaStatus_>{},
            "Address", &DeployedServiceReplicaQueryResult::address_,
            "ServicePackageActivationId", Common::JsonConditionalMember<&DeployedServiceReplicaQueryResult::servicePackageActivationIdFilterSPtr_,
                [](auto const & model) { return model.servicePackageActivationIdFilterSPtr_ != nullptr; }>{},
            "HostProcessId", Common::JsonWireMember<&DeployedServiceReplicaQueryResult::hostProcessId_>{},
            "ReconfigurationInformation", Common::JsonConditionalMember<&DeployedServiceReplicaQueryResult::reconfigurationInformation_, isStateful>{}};
    };
}
