// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ConstraintTypes.h"

import std;
import opensf.common.formatting;
import opensf.loadbalancing.constraints;

using namespace Common;
using namespace Reliability::LoadBalancingComponent;

void ReplicaExclusionStaticConstraint::GetTargetNodes(
    TempSolution const& tempSolution,
    PlacementReplica const* replica,
    NodeSet & candidateNodes,
    NodeToConstraintDiagnosticsDataMapSPtr const nodeToConstraintDiagnosticsDataMapSPtr /* = nullptr */) const
{
    (void)tempSolution;
    (void)nodeToConstraintDiagnosticsDataMapSPtr;

    replica->Partition->ForEachExistingReplica([&](PlacementReplica const* r)
    {
        if (r != replica && r->Role == replica->Role)
        {
            candidateNodes.Delete(r->Node);
        }
    }, true, true);
}

bool ReplicaExclusionStaticConstraint::CheckReplica(TempSolution const& tempSolution, PlacementReplica const* replica, NodeEntry const* target) const
{
    (void)tempSolution;

    ASSERT_IF(replica == nullptr || target == nullptr, "Replica or target node are empty {0} {1}", replica, target);

    if (replica->Node == target)
    {
        return true;
    }
    else
    {
        PlacementReplica const* targetReplica = replica->Partition->GetReplica(target);

        return (targetReplica == nullptr || replica->Role != targetReplica->Role);
    }
}

ReplicaExclusionDynamicSubspace::ReplicaExclusionDynamicSubspace()
{
}

void ReplicaExclusionDynamicSubspace::GetTargetNodes(
    TempSolution const& tempSolution,
    PlacementReplica const* replica,
    NodeSet & candidateNodes,
    bool useNodeBufferCapacity,
	NodeToConstraintDiagnosticsDataMapSPtr const nodeToConstraintDiagnosticsDataMapSPtr /* = nullptr */) const
{
    (void)useNodeBufferCapacity;
	(void)nodeToConstraintDiagnosticsDataMapSPtr;

    auto const& replicaPlacement = tempSolution.PartitionPlacements[replica->Partition];

    for (auto it = replicaPlacement.Data.begin(); it != replicaPlacement.Data.end(); ++it)
    {
        if (!(it->second.size() == 1 && *(it->second.begin()) == replica))
        {
            candidateNodes.Delete(it->first);
        }
    }
}

IViolationUPtr ReplicaExclusionDynamicConstraint::GetViolations(
    TempSolution const& tempSolution,
    bool changedOnly,
    bool relaxed,
    bool useNodeBufferCapacity,
    Random& random) const
{
    (void)relaxed; // this is hard constraint and will never be relaxed
    (void)useNodeBufferCapacity;
    (void)random;
    std::set<PartitionEntry const*> invalidPartitions;

    tempSolution.ForEachPartition(changedOnly, [&](PartitionEntry const* partition) -> bool
    {
        ReplicaPlacement const& replicaPlacement = tempSolution.PartitionPlacements[partition];
        ASSERT_IFNOT(replicaPlacement.Data.size() <= replicaPlacement.ReplicaCount, "Replica placement size {0} should be <= placed replica count {1}", replicaPlacement.Data.size(), replicaPlacement.ReplicaCount);

        if (replicaPlacement.Data.size() < replicaPlacement.ReplicaCount)
        {
            invalidPartitions.insert(partition);
        }

        return true;
    });

    return std::make_unique<PartitionSetViolation>(std::move(invalidPartitions));
}

ConstraintCheckResult ReplicaExclusionDynamicConstraint::CheckSolutionAndGenerateSubspace(
    TempSolution const& tempSolution,
    bool changedOnly,
    bool relaxed,
    bool useNodeBufferCapacity,
    Random & random,
	std::shared_ptr<IConstraintDiagnosticsData> const diagnosticsDataPtr /* = nullptr */) const
{
    (void)relaxed; // this is hard constraint and will never be relaxed
    (void)useNodeBufferCapacity;

    PlacementReplicaSet invalidReplicas;

    tempSolution.ForEachPartition(changedOnly, [&](PartitionEntry const* partition) -> bool
    {
        ReplicaPlacement const& replicaPlacement = tempSolution.PartitionPlacements[partition];
        ASSERT_IFNOT(replicaPlacement.Data.size() <= replicaPlacement.ReplicaCount, "Replica placement size {0} should be <= placed replica count {1}", replicaPlacement.Data.size(), replicaPlacement.ReplicaCount);

        if (replicaPlacement.Data.size() < replicaPlacement.ReplicaCount)
        {
            for (auto itNode = replicaPlacement.Data.begin(); itNode != replicaPlacement.Data.end(); ++itNode)
            {
                std::size_t replicaCount = itNode->second.size();
                if (replicaCount > 1)
                {
                    int index = random.Next(static_cast<int>(replicaCount));

                    auto itReplica = itNode->second.begin();

                    for (int i = 0; i < static_cast<int>(replicaCount); ++i)
                    {
                        if (i != index)
                        {
                            invalidReplicas.insert(*itReplica);

                            //Diagnostics
                            if (diagnosticsDataPtr != nullptr)
                            {
                                diagnosticsDataPtr->changed_ = true;

                                BasicDiagnosticInfo info;
                                auto rxD = std::static_pointer_cast<ReplicaExclusionDynamicConstraintDiagnosticsData>(diagnosticsDataPtr);

                                info.serviceName_ = (*itReplica)->Partition->Service->Name;
                                info.AddPartition((*itReplica)->Partition->PartitionId);
                                info.AddNode(itNode->first->NodeId,
                                    (diagnosticsDataPtr->plbNodesPtr_ != nullptr)
                                    ? (*(diagnosticsDataPtr->plbNodesPtr_)).at(itNode->first->NodeIndex).NodeDescriptionObj.NodeName
                                    : L"");

                                rxD->AddBasicDiagnosticsInfo(std::move(info));
                            }
                        }
                        ++itReplica;
                    }
                }
            }
        }

        return true;
    });

    return ConstraintCheckResult(std::make_unique<ReplicaExclusionDynamicSubspace>(), std::move(invalidReplicas));
}
