// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Reliability
{
#define DECLARE_RELIABILITY_STRUCTURED_TRACE(trace_name, ...) Common::TraceEventWriter<__VA_ARGS__> trace_name

    class ReliabilityEventSource
    {
    public:
        DECLARE_RELIABILITY_STRUCTURED_TRACE(ServiceDescription,
            uint16,
            std::wstring,
            std::wstring,
            std::wstring,
            ServiceModel::ServicePackageVersionInstance,
            int32,
            int32,
            int32,
            std::wstring);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ReplicaDescription,
            uint16,
            std::wstring,
            Federation::NodeInstance,
            int64,
            int64,
            int64,
            int64,
            ServiceModel::ServicePackageVersionInstance);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ReplicaMessageBody,
            uint16,
            FailoverUnitDescription,
            uint64,
            Reliability::ReplicaDescription,
            std::wstring,
            std::wstring,
            int32,
            int32,
            uint64);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ReplicaReplyMessageBody,
            uint16,
            FailoverUnitDescription,
            Reliability::ReplicaDescription,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ConfigurationMessageBody,
            uint16,
            FailoverUnitDescription,
            uint64,
            std::vector<Reliability::ReplicaDescription>);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ConfigurationReplyMessageBody,
            uint16,
            FailoverUnitDescription,
            std::vector<Reliability::ReplicaDescription>,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(FailoverUnitMessageBody,
            uint16,
            FailoverUnitDescription);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(FailoverUnitReplyMessageBody,
            uint16,
            FailoverUnitDescription,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ReplicaInfo,
            uint16,
            std::wstring,
            std::wstring,
            std::wstring,
            Reliability::ReplicaDescription);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(FailoverUnitInfo,
            uint16,
            Common::Guid,
            int,
            int,
            Reliability::Epoch,
            Reliability::Epoch,
            Reliability::Epoch,
            bool,
            bool, // islocalreplicadeleted
            std::vector<Reliability::ReplicaInfo>);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(NodeUpAckMessageBody,
            uint16,
            bool,
            int64,
            Common::FabricVersionInstance,
            std::vector<Reliability::UpgradeDescription>);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ReplicaUpMessageBody,
            uint16,
            bool,
            bool,
            std::vector<Reliability::FailoverUnitInfo>,
            std::vector<Reliability::FailoverUnitInfo>);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(UpgradeDescription,
            uint16,
            ServiceModel::ApplicationUpgradeSpecification);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ReplicaListMessageBody,
            uint16,
            std::wstring);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ReportFaultMessageBody,
            uint16,
            Reliability::FailoverUnitDescription,
            Reliability::ReplicaDescription,
            Reliability::FaultType::Trace,
            Common::ActivityDescription);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(FailoverUnitId,
            uint16,
            Common::Guid);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(DeactivateMessageBody,
            uint16,
            FailoverUnitDescription,
            uint64,
            std::vector<Reliability::ReplicaDescription>,
            bool,
            Reliability::ReplicaDeactivationInfo);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(DoReconfigurationMessageBody,
            uint16,
            FailoverUnitDescription,
            uint64,
            std::vector<Reliability::ReplicaDescription>,
            Common::TimeSpan);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(SystemServiceLocation,
            uint16,
            Federation::NodeInstance,
            Common::Guid,
            int64,
            int64);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(StatefulServiceReplicaSetTrace,
            uint16,
            std::wstring,
            std::wstring,
            int64);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(StatelessServiceReplicaSetTrace,
            uint16,
            std::wstring,
            int64);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(NodeFabricUpgradeReplyMessageBody,
            uint16,
            Common::FabricVersionInstance);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(NodeUpdateServiceReplyMessageBody,
            uint16,
            std::wstring,
            uint64,
            uint64);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(NodeActivateRequestMessageBody,
            uint16,
            int64,
            Reliability::FailoverManagerId);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(NodeDeactivateRequestMessageBody,
            uint16,
            int64,
            Reliability::FailoverManagerId);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(NodeActivateReplyMessageBody,
            uint16,
            int64);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(NodeDeactivateReplyMessageBody,
            uint16,
            int64);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(NodeUpgradeReplyMessageBody,
            uint16,
            ServiceModel::ApplicationIdentifier,
            uint64,
            Reliability::ReplicaUpMessageBody);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(GetLSNReplyMessageBody,
            uint16,
            FailoverUnitDescription,
            Reliability::ReplicaDescription,
            Reliability::ReplicaDeactivationInfo,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(RAReplicaMessageBody,
            uint16,
            FailoverUnitDescription,
            uint64,
            Reliability::ReplicaDescription,
            Reliability::ServiceDescription,
            Reliability::ReplicaDeactivationInfo);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ActivateMessageBody,
            uint16,
            FailoverUnitDescription,
            uint64,
            std::vector<Reliability::ReplicaDescription>,
            Reliability::ReplicaDeactivationInfo);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(BeginCreateService,
            Common::ActivityId,
            Reliability::ServiceDescription,
            std::vector<Reliability::ConsistencyUnitDescription>);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(EndCreateService,
            Common::ActivityId,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(BeginUpdateSystemService,
            Common::ActivityId,
            std::wstring,
            Naming::ServiceUpdateDescription);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(BeginUpdateUserService,
            Common::ActivityId,
            Reliability::ServiceDescription);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(EndUpdateService,
            Common::ActivityId,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(BeginDeleteService,
            Common::ActivityId,
            std::wstring,
            bool,
            uint64);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(EndDeleteService,
            Common::ActivityId,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(BeginQuery,
            Common::ActivityId,
            std::wstring);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(EndQuery,
            Common::ActivityId,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(BeginDeactivateNodes,
            Common::ActivityId,
            std::wstring,
            std::wstring);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(EndDeactivateNodes,
            Common::ActivityId,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(BeginRemoveNodeDeactivations,
            Common::ActivityId,
            std::wstring);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(EndRemoveNodeDeactivations,
            Common::ActivityId,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(BeginGetNodeDeactivationStatus,
            Common::ActivityId,
            std::wstring);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(EndGetNodeDeactivationsStatus,
            Common::ActivityId,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(BeginNodeStateRemoved,
            Common::ActivityId,
            Federation::NodeId);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(EndNodeStateRemoved,
            Common::ActivityId,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(BeginRecoverPartitions,
            Common::ActivityId);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(EndRecoverPartitions,
            Common::ActivityId,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(BeginRecoverPartition,
            Common::ActivityId,
            PartitionId);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(EndRecoverPartition,
            Common::ActivityId,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(BeginRecoverServicePartitions,
            Common::ActivityId,
            std::wstring);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(EndRecoverServicePartitions,
            Common::ActivityId,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(BeginRecoverSystemPartitions,
            Common::ActivityId);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(EndRecoverSystemPartitions,
            Common::ActivityId,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(BeginGetServiceDescription,
            Common::ActivityId,
            std::wstring,
            bool);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(EndGetServiceDescription,
            Common::ActivityId,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ServiceTypeInfo,
            uint16,
            ServiceModel::VersionedServiceTypeIdentifier,
            std::wstring);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ServiceTypeNotificationRequestMessageBody,
            uint16,
            std::vector<Reliability::ServiceTypeInfo>);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ServiceTypeNotificationReplyMessageBody,
            uint16,
            std::vector<Reliability::ServiceTypeInfo>);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(DeleteReplicaMessageBody,
            uint16,
            FailoverUnitDescription,
            uint64,
            Reliability::ReplicaDescription,
            Reliability::ServiceDescription,
            bool);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ServiceTableUpdateMessageBody,
            uint16,
            GenerationNumber,
            uint64,
            Common::VersionRangeCollection,
            int64,
            bool);

        ReliabilityEventSource();

        static Common::Global<ReliabilityEventSource> Events;

    };
}
