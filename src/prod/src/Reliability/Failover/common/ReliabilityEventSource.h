// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
#define DECLARE_RELIABILITY_STRUCTURED_TRACE(trace_name, ...) Common::TraceEventWriter<__VA_ARGS__> trace_name

    class ReliabilityEventSource
    {
    public:
        DECLARE_RELIABILITY_STRUCTURED_TRACE(ServiceDescription,
            std::uint16_t,
            std::wstring,
            std::wstring,
            std::wstring,
            ServiceModel::ServicePackageVersionInstance,
            std::int32_t,
            std::int32_t,
            std::int32_t,
            std::wstring);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ReplicaDescription,
            std::uint16_t,
            std::wstring,
            Federation::NodeInstance,
            std::int64_t,
            std::int64_t,
            std::int64_t,
            std::int64_t,
            ServiceModel::ServicePackageVersionInstance);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ReplicaMessageBody,
            std::uint16_t,
            FailoverUnitDescription,
            std::uint64_t,
            Reliability::ReplicaDescription,
            std::wstring,
            std::wstring,
            std::int32_t,
            std::int32_t,
            std::uint64_t);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ReplicaReplyMessageBody,
            std::uint16_t,
            FailoverUnitDescription,
            Reliability::ReplicaDescription,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ConfigurationMessageBody,
            std::uint16_t,
            FailoverUnitDescription,
            std::uint64_t,
            std::vector<Reliability::ReplicaDescription>);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ConfigurationReplyMessageBody,
            std::uint16_t,
            FailoverUnitDescription,
            std::vector<Reliability::ReplicaDescription>,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(FailoverUnitMessageBody,
            std::uint16_t,
            FailoverUnitDescription);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(FailoverUnitReplyMessageBody,
            std::uint16_t,
            FailoverUnitDescription,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ReplicaInfo,
            std::uint16_t,
            std::wstring,
            std::wstring,
            std::wstring,
            Reliability::ReplicaDescription);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(FailoverUnitInfo,
            std::uint16_t,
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
            std::uint16_t,
            bool,
            std::int64_t,
            Common::FabricVersionInstance,
            std::vector<Reliability::UpgradeDescription>);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ReplicaUpMessageBody,
            std::uint16_t,
            bool,
            bool,
            std::vector<Reliability::FailoverUnitInfo>,
            std::vector<Reliability::FailoverUnitInfo>);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(UpgradeDescription,
            std::uint16_t,
            ServiceModel::ApplicationUpgradeSpecification);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ReplicaListMessageBody,
            std::uint16_t,
            std::wstring);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ReportFaultMessageBody,
            std::uint16_t,
            Reliability::FailoverUnitDescription,
            Reliability::ReplicaDescription,
            Reliability::FaultType::Trace,
            Common::ActivityDescription);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(FailoverUnitId,
            std::uint16_t,
            Common::Guid);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(DeactivateMessageBody,
            std::uint16_t,
            FailoverUnitDescription,
            std::uint64_t,
            std::vector<Reliability::ReplicaDescription>,
            bool,
            Reliability::ReplicaDeactivationInfo);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(DoReconfigurationMessageBody,
            std::uint16_t,
            FailoverUnitDescription,
            std::uint64_t,
            std::vector<Reliability::ReplicaDescription>,
            Common::TimeSpan);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(SystemServiceLocation,
            std::uint16_t,
            Federation::NodeInstance,
            Common::Guid,
            std::int64_t,
            std::int64_t);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(StatefulServiceReplicaSetTrace,
            std::uint16_t,
            std::wstring,
            std::wstring,
            std::int64_t);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(StatelessServiceReplicaSetTrace,
            std::uint16_t,
            std::wstring,
            std::int64_t);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(NodeFabricUpgradeReplyMessageBody,
            std::uint16_t,
            Common::FabricVersionInstance);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(NodeUpdateServiceReplyMessageBody,
            std::uint16_t,
            std::wstring,
            std::uint64_t,
            std::uint64_t);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(NodeActivateRequestMessageBody,
            std::uint16_t,
            std::int64_t,
            Reliability::FailoverManagerId);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(NodeDeactivateRequestMessageBody,
            std::uint16_t,
            std::int64_t,
            Reliability::FailoverManagerId);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(NodeActivateReplyMessageBody,
            std::uint16_t,
            std::int64_t);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(NodeDeactivateReplyMessageBody,
            std::uint16_t,
            std::int64_t);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(NodeUpgradeReplyMessageBody,
            std::uint16_t,
            ServiceModel::ApplicationIdentifier,
            std::uint64_t,
            Reliability::ReplicaUpMessageBody);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(GetLSNReplyMessageBody,
            std::uint16_t,
            FailoverUnitDescription,
            Reliability::ReplicaDescription,
            Reliability::ReplicaDeactivationInfo,
            Common::ErrorCode);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(RAReplicaMessageBody,
            std::uint16_t,
            FailoverUnitDescription,
            std::uint64_t,
            Reliability::ReplicaDescription,
            Reliability::ServiceDescription,
            Reliability::ReplicaDeactivationInfo);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ActivateMessageBody,
            std::uint16_t,
            FailoverUnitDescription,
            std::uint64_t,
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
            std::uint64_t);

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
            std::uint16_t,
            ServiceModel::VersionedServiceTypeIdentifier,
            std::wstring);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ServiceTypeNotificationRequestMessageBody,
            std::uint16_t,
            std::vector<Reliability::ServiceTypeInfo>);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ServiceTypeNotificationReplyMessageBody,
            std::uint16_t,
            std::vector<Reliability::ServiceTypeInfo>);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(DeleteReplicaMessageBody,
            std::uint16_t,
            FailoverUnitDescription,
            std::uint64_t,
            Reliability::ReplicaDescription,
            Reliability::ServiceDescription,
            bool);

        DECLARE_RELIABILITY_STRUCTURED_TRACE(ServiceTableUpdateMessageBody,
            std::uint16_t,
            GenerationNumber,
            std::uint64_t,
            Common::VersionRangeCollection,
            std::int64_t,
            bool);

        ReliabilityEventSource();

        static Common::Global<ReliabilityEventSource> Events;

    };
}
