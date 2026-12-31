// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    namespace ReconfigurationAgentComponent
    {
        namespace Node
        {
            class ServiceTypeUpdatePendingLists
            {
            public:
                ServiceTypeUpdatePendingLists();

                bool TryUpdateServiceTypeLists(
                    ServiceTypeUpdateKind::Enum updateEvent,
                    ServiceModel::ServiceTypeIdentifier const& serviceTypeId);
                bool TryUpdatePartitionLists(
                    ServiceTypeUpdateKind::Enum updateEvent,
                    PartitionId const& partitionId);

                bool HasPendingUpdates() const;

                struct MessageDescription
                {
                    MessageDescription();

                    ServiceTypeUpdateKind::Enum UpdateEvent;
                    std::uint64_t SequenceNumber;
                    std::vector<ServiceModel::ServiceTypeIdentifier> ServiceTypes;
                    std::vector<PartitionId> Partitions;
                };

                bool TryGetMessage(/* [out] */ MessageDescription & description);

                typedef enum { Stale, NoPending, HasPending } ProcessReplyResult;
                ProcessReplyResult TryProcessReply(ServiceTypeUpdateKind::Enum updateEvent, std::uint64_t sequenceNumber);

            private:
                bool CancelPendingOtherServiceTypeUpdate(
                    ServiceTypeUpdateKind::Enum updateEvent,
                    ServiceModel::ServiceTypeIdentifier const& serviceTypeId);
                bool AddPendingServiceTypeUpdate(
                    ServiceTypeUpdateKind::Enum updateEvent,
                    ServiceModel::ServiceTypeIdentifier const& serviceTypeId,
                    bool shouldIncrement);

                bool AddDisabledPartition(
                    PartitionId const& partitionId,
                    bool shouldIncrement);
                bool RemoveDisabledPartition(
                    PartitionId const& partitionId,
                    bool shouldIncrement);

                template<typename T>
                bool RemoveFromList(std::set<T> & list, T const& item);

                template<typename T>
                bool AddToListIfDoesNotExist(std::set<T> & list, T const& item);

                bool HasPendingUpdates(ServiceTypeUpdateKind::Enum updateEvent) const;

                bool TryGetNextMessageKind(/* [out] */ ServiceTypeUpdateKind::Enum & kind) const;

                bool ShouldIncrementSeqNumForKind(ServiceTypeUpdateKind::Enum updateEvent) const;

                void GetPendingServiceTypes(
                    ServiceTypeUpdateKind::Enum updateEvent,
                    /* [out] */ std::vector<ServiceModel::ServiceTypeIdentifier> & serviceTypes,
                    /* [out] */ std::uint64_t & sequenceNumber);
                void GetPendingPartitions(
                    /* [out] */ std::vector<PartitionId> & partitions,
                    /* [out] */ std::uint64_t & sequenceNumber);

                // Message sequence number for service type disabled/enabled processing
                Common::atomic_uint64 serviceTypeUpdateMsgSeqNum_;

                // Whether or not there are disabled partitions for which a reply from FM is pending
                bool hasPendingPartitionUpdates_;

                 // Disabled ServiceTypes for which a reply from FM is pending
                std::set<ServiceModel::ServiceTypeIdentifier> pendingDisabledServices_;

                // Enabled ServiceTypes for which a reply from FM is pending
                std::set<ServiceModel::ServiceTypeIdentifier> pendingEnabledServices_;

                // Complete set of partitions that are disabled
                std::set<PartitionId> disabledPartitions_;
            };
        }
    }
}
