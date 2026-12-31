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
        class ReplicaConfiguration
        {
        public:
            using ConfigurationReplicaStore = std::map<Federation::NodeId, Reliability::ReplicaDescription>;

            bool IsConfigurationMessageBodyStale(
                std::int64_t localReplicaId,
                std::vector<Reliability::ReplicaDescription> const & replicaDescriptions,
                ConfigurationReplicaStore const & configurationReplicas) const;

            bool CheckConfigurationMessageBodyForUpdates(
                std::int64_t localReplicaId,
                std::vector<Reliability::ReplicaDescription> const & replicaDescriptions,
                bool shouldApply, 
                ConfigurationReplicaStore & configurationReplicas) const;

            void GetReplicaCountForPCAndCC(
                std::vector<Reliability::ReplicaDescription> const & replicaDescriptions,
                int & ccCount,
                int & ccNonDroppedCount,
                int & pcCount,
                int & pcNonDroppedCount) const;

            void CreateReplicatorConfigurationList(
                ConfigurationReplicaStore const & store,
                bool isPrimaryChangeBetweenPCAndCC,
                bool isUpdateCatchupConfiguration,
                Common::ScopedHeap & heap,
                /* [out] */ std::vector<::FABRIC_REPLICA_INFORMATION> & cc,
                /* [out] */ std::vector<::FABRIC_REPLICA_INFORMATION> & pc,
                /* [out] */ std::vector<Reliability::ReplicaDescription const *> & tombstoneReplicas) const;

            FABRIC_REPLICA_INFORMATION CreateReplicaInformation(
                Common::ScopedHeap & heap,
                Reliability::ReplicaDescription const & description,
                ReplicaRole::Enum role,
                bool setProgress,
                bool mustCatchup) const;

        private:
            bool TryAddCCReplicaToList(
                Common::ScopedHeap & heap,
                Reliability::ReplicaDescription const & description,
                bool isPrimaryChangeBetweenPCAndCC,
                bool setMustCatchupFlagIfRoleIsPrimary,
                /* [in][out] */ std::vector<::FABRIC_REPLICA_INFORMATION> & v) const;

            bool TryAddPCReplicaToList(
                Common::ScopedHeap & heap,
                Reliability::ReplicaDescription const & description,
                bool isPrimaryChangeBetweenPCAndCC,
                bool setMustCatchupFlagIfRoleIsPrimary,
                /* [in][out] */ std::vector<::FABRIC_REPLICA_INFORMATION> & v) const;

            bool TryAddReplicaToList(
                Common::ScopedHeap & heap,
                Reliability::ReplicaDescription const & description,
                ReplicaRole::Enum role,
                bool setMustCatchupFlagIfRoleIsPrimary,
                /* [in][out] */ std::vector<::FABRIC_REPLICA_INFORMATION> & v) const;
        };
    }
}
