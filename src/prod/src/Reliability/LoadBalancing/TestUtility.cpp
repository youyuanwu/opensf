// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "TestUtility.h"
#include "Common/Parse.h"
#include "EngineTypes.h"
#include "ServiceModel/reliability/failover/AddRemoveIncrementalNamedPartitionScalingMechanism.h"
#include "ServiceModel/reliability/failover/InstanceCountScalingMechanism.h"
#include "ServiceModel/reliability/failover/AveragePartitionLoadScalingTrigger.h"
#include "ServiceModel/reliability/failover/AverageServiceLoadScalingTrigger.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Reliability::LoadBalancingComponent;
using namespace PlacementAndLoadBalancingUnitTest;


std::wstring const ItemDelimiter = L",";
std::wstring const PairDelimiter = L"/";

StringLiteral const PLBTestSource("PLBTest");

Federation::NodeId PlacementAndLoadBalancingUnitTest::CreateNodeId(int id)
{
    return Federation::NodeId(Common::LargeInteger(0, id));
}

Federation::NodeInstance PlacementAndLoadBalancingUnitTest::CreateNodeInstance(int id, std::uint64_t instance)
{
    return Federation::NodeInstance(CreateNodeId(id), instance);
}

Guid PlacementAndLoadBalancingUnitTest::CreateGuid(int i)
{
    return Guid(i, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}

int PlacementAndLoadBalancingUnitTest::GetNodeId(Federation::NodeId nodeId)
{
    return static_cast<int>(nodeId.IdValue.Low);
}

int PlacementAndLoadBalancingUnitTest::GetFUId(Guid fuId)
{
    return static_cast<int>(fuId.AsGUID().Data1);
}

std::vector<std::wstring> PlacementAndLoadBalancingUnitTest::GetActionListString(std::map<Guid, FailoverUnitMovement> const& actionList)
{
    std::vector<std::wstring> ret;

    for (auto const& actionPair : actionList)
    {
        std::vector<FailoverUnitMovement::PLBAction> const& allActions = actionPair.second.Actions;
        auto itMovePrimary = std::find_if(allActions.begin(), allActions.end(), [](FailoverUnitMovement::PLBAction action)
        {
            return action.Action == FailoverUnitMovementType::MovePrimary;
        });

        for (FailoverUnitMovement::PLBAction currentAction : allActions)
        {
            std::wstring result;
            StringWriter w(result);

            w.Write("{0} ", GetFUId(actionPair.first));

            switch (currentAction.Action)
            {
            case FailoverUnitMovementType::MoveInstance:

                w.Write("move instance {0}=>{1}", GetNodeId(currentAction.SourceNode), GetNodeId(currentAction.TargetNode));

                break;

            case FailoverUnitMovementType::MoveSecondary:
                if (itMovePrimary != allActions.end() && 
                    currentAction.SourceNode == itMovePrimary->TargetNode && 
                    currentAction.TargetNode == itMovePrimary->SourceNode)
                {
                    w.Write("swap primary {0}<=>{1}", GetNodeId(itMovePrimary->SourceNode), GetNodeId(itMovePrimary->TargetNode));
                    itMovePrimary = allActions.end();
                }
                else
                {
                    w.Write("move secondary {0}=>{1}", GetNodeId(currentAction.SourceNode), GetNodeId(currentAction.TargetNode));
                }

                break;

            case FailoverUnitMovementType::MovePrimary:
                result.clear();
                break;

            case FailoverUnitMovementType::SwapPrimarySecondary:
                w.Write("swap primary {0}<=>{1}", GetNodeId(currentAction.SourceNode), GetNodeId(currentAction.TargetNode));
                break;

            case FailoverUnitMovementType::AddPrimary:
                w.Write("add primary {0}", GetNodeId(currentAction.TargetNode));
                break;

            case FailoverUnitMovementType::AddSecondary:
                w.Write("add secondary {0}", GetNodeId(currentAction.TargetNode));
                break;

            case FailoverUnitMovementType::AddInstance:
                w.Write("add instance {0}", GetNodeId(currentAction.TargetNode));
                break;

            case FailoverUnitMovementType::RequestedPlacementNotPossible:
                w.Write("void movement on {0}", GetNodeId(currentAction.SourceNode));
                break;

            case FailoverUnitMovementType::DropPrimary:
                w.Write("drop primary {0}", GetNodeId(currentAction.SourceNode));
                break;

            case FailoverUnitMovementType::DropSecondary:
                w.Write("drop secondary {0}", GetNodeId(currentAction.SourceNode));
                break;

            case FailoverUnitMovementType::DropInstance:
                w.Write("drop instance {0}", GetNodeId(currentAction.SourceNode));
                break;

            case FailoverUnitMovementType::PromoteSecondary:
                w.Write("promote secondary {0}", GetNodeId(currentAction.TargetNode));
                break;

            default:
                Assert::CodingError("Unknown Replica Move Type");
                break;
            }

            if (!result.empty())
            {
                ret.push_back(result);
            }
        }

        if (itMovePrimary != allActions.end())
        {
            std::wstring result;
            StringWriter w(result);

            w.Write("{0} ", GetFUId(actionPair.first));

            w.Write("move primary");
            w.Write(" {0}=>{1}", GetNodeId(itMovePrimary->SourceNode), GetNodeId(itMovePrimary->TargetNode));

            ret.push_back(result);
        }
    }

    Trace.WriteInfo(PLBTestSource, "{0}", ret);

    return ret;
}

std::size_t PlacementAndLoadBalancingUnitTest::GetActionRawCount(std::map<Guid, FailoverUnitMovement> const& actionList)
{
    std::size_t sum = 0;
    for (auto it = actionList.begin(); it != actionList.end(); ++it)
    {
        sum += it->second.Actions.size();
    }
    return sum;
}

bool PlacementAndLoadBalancingUnitTest::ActionMatch(std::wstring const& expected, std::wstring const& actual)
{
    std::vector<std::wstring> expectedList;
    std::vector<std::wstring> actualList;

    StringUtility::Split<std::wstring>(expected, expectedList, std::wstring(L" =<>"));
    StringUtility::Split<std::wstring>(actual, actualList, std::wstring(L" =<>"));

    if (expectedList.size() != actualList.size())
    {
        return false;
    }

    for (std::size_t i = 0; i < expectedList.size(); ++i)
    {
        if (!OneOfMatch(expectedList[i], actualList[i]) &&
            expectedList[i] != L"*")
        {
            return false;
        }
    }

    return true;
}

bool PlacementAndLoadBalancingUnitTest::OneOfMatch(std::wstring const& expected, std::wstring const& actual)
{
    std::vector<std::wstring> expectedCandidates;
    StringUtility::Split<std::wstring>(expected, expectedCandidates, std::wstring(L"|"));

    bool match = false;
    for (std::size_t i = 0; i < expectedCandidates.size(); ++i)
    {
        if (expectedCandidates[i] == actual)
        {
            match = true;
            break;
        }
    }

    return match;
}

std::vector<ReplicaDescription> PlacementAndLoadBalancingUnitTest::CreateReplicas(std::wstring replicas, std::vector<bool>& isReplicaUp)
{
    StringCollection replicaSet;
    std::vector<ReplicaDescription> replicaDescription;
    StringUtility::Split<std::wstring>(replicas, replicaSet, ItemDelimiter);

    if (replicaSet.size() != isReplicaUp.size())
    {
        return replicaDescription;
    }

    for (int i = 0; i < replicaSet.size(); i++)
    {
        replicaDescription.push_back(CreateReplicas(replicaSet[i], isReplicaUp[i])[0]);
    }

    return replicaDescription;
}

std::vector<ReplicaDescription> PlacementAndLoadBalancingUnitTest::CreateReplicas(std::wstring replicas, bool isUp)
{
    std::vector<ReplicaDescription> replicaVector;

    // format [replica1], [replica2], ...
    // each replica: [replicaRole]/[nodeIndex]/[IsToBePromoted][IsMoveInProgress][IsToBeDropped][IsInBuild]
    // replicaRole: P or S or SB
    // the last three descriptions optional inputs: PDB; treated as false by default
    StringCollection placement;
    StringUtility::Split<std::wstring>(replicas, placement, ItemDelimiter);

    for (std::wstring const& replica : placement)
    {
        StringCollection replicaFields;
        StringUtility::Split<std::wstring>(replica, replicaFields, PairDelimiter);

        ReplicaRole::Enum role = ReplicaRole::None;
        Reliability::ReplicaStates::Enum state = Reliability::ReplicaStates::Ready;
        StringUtility::TrimSpaces(replicaFields[0]);

        if (replicaFields[0] == L"P")
        {
            role = ReplicaRole::Primary;
        }
        else if (replicaFields[0] == L"S" || replicaFields[0] == L"I")
        {
            role = ReplicaRole::Secondary;
        }
        else if (replicaFields[0] == L"N")
        {
            role = ReplicaRole::None;
        }
        else if (replicaFields[0] == L"SB")
        {
            role = ReplicaRole::StandBy;
            state = Reliability::ReplicaStates::StandBy;
        }
        else if (replicaFields[0] == L"D")
        {
            role = ReplicaRole::Dropped;
            state = Reliability::ReplicaStates::Dropped;
        }

        int nodeIndex = Int32_Parse(replicaFields[1]);
        Reliability::ReplicaFlags::Enum flags = Reliability::ReplicaFlags::None;

        if (replicaFields.size() >= 3)
        {
            std::wstring properties = replica.substr(replicaFields[0].length() + replicaFields[1].length() + 2);

            if (StringUtility::Contains<std::wstring>(properties, L"B"))
            {
                state = Reliability::ReplicaStates::InBuild;
            }

            if (StringUtility::Contains<std::wstring>(properties, L"I"))
            {
                flags = static_cast<Reliability::ReplicaFlags::Enum>(flags ^ Reliability::ReplicaFlags::PrimaryToBeSwappedOut);
            }

            if (StringUtility::Contains<std::wstring>(properties, L"J"))
            {
                flags = static_cast<Reliability::ReplicaFlags::Enum>(flags ^ Reliability::ReplicaFlags::PrimaryToBePlaced);
            }

            if (StringUtility::Contains<std::wstring>(properties, L"K"))
            {
                flags = static_cast<Reliability::ReplicaFlags::Enum>(flags ^ Reliability::ReplicaFlags::ReplicaToBePlaced);
            }

            if (StringUtility::Contains<std::wstring>(properties, L"V"))
            {
                flags = static_cast<Reliability::ReplicaFlags::Enum>(flags ^ Reliability::ReplicaFlags::MoveInProgress);
            }

            if (StringUtility::Contains<std::wstring>(properties, L"D"))
            {
                flags = static_cast<Reliability::ReplicaFlags::Enum>(flags ^ Reliability::ReplicaFlags::ToBeDroppedByFM);
            }

            if (StringUtility::Contains<std::wstring>(properties, L"R"))
            {
                flags = static_cast<Reliability::ReplicaFlags::Enum>(flags ^ Reliability::ReplicaFlags::ToBeDroppedByPLB);
            }

            if (StringUtility::Contains<std::wstring>(properties, L"T"))
            {
                flags = static_cast<Reliability::ReplicaFlags::Enum>(flags ^ Reliability::ReplicaFlags::ToBeDroppedForNodeDeactivation);
            }

            if (StringUtility::Contains<std::wstring>(properties, L"P"))
            {
                flags = static_cast<Reliability::ReplicaFlags::Enum>(flags ^ Reliability::ReplicaFlags::ToBePromoted);
            }

            if (StringUtility::Contains<std::wstring>(properties, L"N"))
            {
                flags = static_cast<Reliability::ReplicaFlags::Enum>(flags ^ Reliability::ReplicaFlags::PendingRemove);
            }

            if (StringUtility::Contains<std::wstring>(properties, L"Z"))
            {
                flags = static_cast<Reliability::ReplicaFlags::Enum>(flags ^ Reliability::ReplicaFlags::Deleted);
            }

            if (StringUtility::Contains<std::wstring>(properties, L"L"))
            {
                flags = static_cast<Reliability::ReplicaFlags::Enum>(flags ^ Reliability::ReplicaFlags::PreferredPrimaryLocation);
            }

            if (StringUtility::Contains<std::wstring>(properties, L"E"))
            {
                flags = static_cast<Reliability::ReplicaFlags::Enum>(flags ^ Reliability::ReplicaFlags::EndpointAvailable);
            }

            if (StringUtility::Contains<std::wstring>(properties, L"M"))
            {
                flags = static_cast<Reliability::ReplicaFlags::Enum>(flags ^ Reliability::ReplicaFlags::PreferredReplicaLocation);
            }
        }

        replicaVector.push_back(ReplicaDescription(
            CreateNodeInstance(nodeIndex, 0),
            role,
            state,
            isUp,   // isUp
            flags));
    }

    return replicaVector;
}

std::vector<ServiceMetric> PlacementAndLoadBalancingUnitTest::CreateMetrics(std::wstring metrics)
{
    StringCollection metricCollection;
    StringUtility::Split<std::wstring>(metrics, metricCollection, ItemDelimiter);

    std::vector<ServiceMetric> metricList;
    for (std::wstring const& metricStr : metricCollection)
    {
        StringCollection metricProperties;
        StringUtility::Split<std::wstring>(metricStr, metricProperties, PairDelimiter);

        ASSERT_IFNOT(metricProperties.size() == 4, "Metric error");

        metricList.emplace_back(std::move(metricProperties[0]), Common::Double_Parse(metricProperties[1]),
            Int32_Parse(metricProperties[2]), Int32_Parse(metricProperties[3]));
    }

    return metricList;
}

std::map<std::wstring, unsigned int> PlacementAndLoadBalancingUnitTest::CreateCapacities(std::wstring capacityStr)
{
    std::map<std::wstring, unsigned int> capacities;
    if (!capacityStr.empty())
    {
        StringCollection capacityCollection;
        StringUtility::Split<std::wstring>(capacityStr, capacityCollection, ItemDelimiter);
        for (int i = 0; i < capacityCollection.size(); ++i)
        {
            StringCollection capacityPair;
            StringUtility::Split<std::wstring>(capacityCollection[i], capacityPair, PairDelimiter);

            ASSERT_IFNOT(capacityPair.size() == 2, "Capacity error");
            capacities.emplace(capacityPair[0], Int32_Parse(capacityPair[1]));
        }
    }

    return capacities;
}

std::map<std::wstring, ApplicationCapacitiesDescription> PlacementAndLoadBalancingUnitTest::CreateApplicationCapacities(std::wstring appCapacities)
{
    std::map<std::wstring, ApplicationCapacitiesDescription> capacityDesc;

    StringCollection capacityCollection;
    StringUtility::Split<std::wstring>(appCapacities, capacityCollection, ItemDelimiter);
    for (std::wstring const& metricStr : capacityCollection)
    {
        StringCollection metricProperties;
        StringUtility::Split<std::wstring>(metricStr, metricProperties, PairDelimiter);

        ASSERT_IFNOT(metricProperties.size() == 4, "CreateApplicationCapacities metric error");

        // Service-domain fixtures also spell integral capacities as "1.0".
        auto parseCapacity = [](std::wstring const & text) {
            return Int32_Parse(text.substr(0, text.find(L'.')));
        };
        std::wstring metricName = metricProperties[0];
        capacityDesc.insert(std::make_pair(metricName,
            ApplicationCapacitiesDescription(std::move(metricProperties[0]), parseCapacity(metricProperties[1]),
                parseCapacity(metricProperties[2]), parseCapacity(metricProperties[3]))));
    }

    return capacityDesc;
}

LoadOrMoveCostDescription PlacementAndLoadBalancingUnitTest::CreateLoadOrMoveCost(
    int failoverUnitId, 
    std::wstring serviceName,
    std::wstring metricName,
    unsigned int primaryLoad,
    unsigned int secondaryLoad)
{
    std::vector<LoadMetric> primaryEntries, secondaryEntries;
    primaryEntries.push_back(LoadMetric(std::wstring(metricName), primaryLoad));
    secondaryEntries.push_back(LoadMetric(std::move(metricName), secondaryLoad));
    LoadOrMoveCostDescription load(CreateGuid(failoverUnitId), std::move(serviceName), true);
    StopwatchTime now = Stopwatch::Now();
    load.MergeLoads(ReplicaRole::Primary, std::move(primaryEntries), now);
    load.MergeLoads(ReplicaRole::Secondary, std::move(secondaryEntries), now, false);
    return load;
}

LoadOrMoveCostDescription PlacementAndLoadBalancingUnitTest::CreateLoadOrMoveCost(
    int failoverUnitId, 
    std::wstring serviceName,
    std::wstring metricName,
    unsigned int instanceLoad)
{
    std::vector<LoadMetric> entries;
    entries.push_back(LoadMetric(std::move(metricName), instanceLoad));
    LoadOrMoveCostDescription load(CreateGuid(failoverUnitId), std::move(serviceName), false);
    StopwatchTime now = Stopwatch::Now();
    load.MergeLoads(ReplicaRole::Secondary, std::move(entries), now);
    return load;
}

LoadOrMoveCostDescription PlacementAndLoadBalancingUnitTest::CreateLoadOrMoveCost(
    int failoverUnitId,
    std::wstring serviceName,
    std::wstring metricName,
    unsigned int primaryLoad,
    std::map<Federation::NodeId, unsigned int> const& secondaryLoads,
    bool isStateful)
{
    std::vector<LoadMetric> primaryEntries;
    primaryEntries.push_back(LoadMetric(std::wstring(metricName), primaryLoad));
    LoadOrMoveCostDescription load(CreateGuid(failoverUnitId), std::move(serviceName), isStateful);
    StopwatchTime now = Stopwatch::Now();
    if (isStateful)
    {
        load.MergeLoads(ReplicaRole::Primary, std::move(primaryEntries), now);
    }

    for (auto sIt = secondaryLoads.begin(); sIt != secondaryLoads.end(); sIt++)
    {
        std::vector<LoadMetric> secondaryEntries;
        secondaryEntries.push_back(LoadMetric(std::wstring(metricName), sIt->second));
        load.MergeLoads(ReplicaRole::Secondary, std::move(secondaryEntries), now, true, sIt->first);
    }

    return load;

}

NodeDescription PlacementAndLoadBalancingUnitTest::CreateNodeDescription(
    int nodeId,
    std::wstring fdPath,
    std::wstring ud,
    std::map<std::wstring, std::wstring> && nodeProperties,
    std::wstring capacityStr,
    bool isUp)
{
    NodeDescription::DomainId fdId = fdPath.empty() ? 
        NodeDescription::DomainId() : Uri(*Reliability::LoadBalancingComponent::Constants::FaultDomainIdScheme, L"", fdPath).Segments;

    //add fdPath and ud as implicit properties
    std::map<std::wstring, std::wstring> nodePropertiesWithImplicitProperties(nodeProperties);

    if (!fdPath.empty())
    {
        Uri fdUri = Uri(*Reliability::LoadBalancingComponent::Constants::FaultDomainIdScheme, L"", fdPath);
        nodePropertiesWithImplicitProperties.insert(std::make_pair(*Reliability::LoadBalancingComponent::Constants::ImplicitFaultDomainId, fdUri.ToString()));
    }

    if (!ud.empty())
    {
        nodePropertiesWithImplicitProperties.insert(std::make_pair(*Reliability::LoadBalancingComponent::Constants::ImplicitUpgradeDomainId, ud));
    }

    return NodeDescription(
        CreateNodeInstance(nodeId, 0),
        isUp,
        Reliability::NodeDeactivationIntent::Enum::None,
        Reliability::NodeDeactivationStatus::Enum::None,
        std::move(nodePropertiesWithImplicitProperties),
        std::move(fdId),
        std::move(ud),
        std::map<std::wstring, unsigned int>(),
        CreateCapacities(capacityStr));
}

NodeDescription PlacementAndLoadBalancingUnitTest::CreateNodeDescriptionWithCapacity(
    int nodeId, 
    std::wstring capacityStr,
    bool isUp)
{
    return NodeDescription(CreateNodeInstance(nodeId, 0), isUp, Reliability::NodeDeactivationIntent::Enum::None, Reliability::NodeDeactivationStatus::Enum::None,
        std::map<std::wstring, std::wstring>(), NodeDescription::DomainId(), std::wstring(), std::map<std::wstring, unsigned int>(), CreateCapacities(capacityStr));
}

Reliability::LoadBalancingComponent::NodeDescription PlacementAndLoadBalancingUnitTest::CreateNodeDescriptionWithResources(int nodeId,
    unsigned int cpuCores,
    unsigned int memoryInMegaBytes,
    std::map<std::wstring, std::wstring> && nodeProperties,
    std::wstring capacityStr,
    std::wstring ud,
    std::wstring fdPath,
    bool isUp)
{
    NodeDescription::DomainId fdId = fdPath.empty() ?
        NodeDescription::DomainId() : Uri(*Reliability::LoadBalancingComponent::Constants::FaultDomainIdScheme, L"", fdPath).Segments;

    std::map<std::wstring, unsigned int> capacities = CreateCapacities(capacityStr);
    capacities.insert(std::make_pair(ServiceModel::Constants::SystemMetricNameCpuCores, cpuCores));
    capacities.insert(std::make_pair(ServiceModel::Constants::SystemMetricNameMemoryInMB, memoryInMegaBytes));

    return NodeDescription(CreateNodeInstance(nodeId, 0),
        isUp,
        Reliability::NodeDeactivationIntent::Enum::None,
        Reliability::NodeDeactivationStatus::Enum::None,
        std::move(nodeProperties),
        std::move(fdId),
        std::wstring(ud),
        std::map<std::wstring, unsigned int>(),
        std::move(capacities));
}

NodeDescription PlacementAndLoadBalancingUnitTest::CreateNodeDescriptionWithPlacementConstraintAndCapacity(
    int nodeId,
    std::wstring capacityStr,
    std::map<std::wstring, std::wstring> && nodeProperties)
{
    std::map<std::wstring, std::wstring> nodePropertiesWithImplicitProperties(nodeProperties);

    return NodeDescription(CreateNodeInstance(nodeId, 0), true, Reliability::NodeDeactivationIntent::Enum::None, Reliability::NodeDeactivationStatus::Enum::None,
        std::move(nodePropertiesWithImplicitProperties), NodeDescription::DomainId(), std::wstring(), std::map<std::wstring, unsigned int>(), CreateCapacities(capacityStr));
}

NodeDescription PlacementAndLoadBalancingUnitTest::CreateNodeDescriptionWithFaultDomainAndCapacity(
    int nodeId, 
    std::wstring fdPath,
    std::wstring capacityStr,
    Reliability::NodeDeactivationIntent::Enum deactivationIntent,
    Reliability::NodeDeactivationStatus::Enum deactivationStatus
    )
{
    NodeDescription::DomainId fdId = fdPath.empty() ? 
        NodeDescription::DomainId() : Uri(*Reliability::LoadBalancingComponent::Constants::FaultDomainIdScheme, L"", fdPath).Segments;

    //add fdPath and ud as implicit properties
    std::map<std::wstring, std::wstring> nodePropertiesWithImplicitProperties;

    if (!fdPath.empty())
    {
        Uri fdUri = Uri(*Reliability::LoadBalancingComponent::Constants::FaultDomainIdScheme, L"", fdPath);
        nodePropertiesWithImplicitProperties.insert(std::make_pair(*Reliability::LoadBalancingComponent::Constants::ImplicitFaultDomainId, fdUri.ToString()));
    }

    return NodeDescription(CreateNodeInstance(nodeId, 0), true, deactivationIntent, deactivationStatus,
        std::move(nodePropertiesWithImplicitProperties), std::move(fdId), std::wstring(), std::map<std::wstring, unsigned int>(), CreateCapacities(capacityStr));
}

NodeDescription PlacementAndLoadBalancingUnitTest::CreateNodeDescriptionWithDomainsAndCapacity(
    int nodeId,
    std::wstring fdPath,
    std::wstring ud,
    std::wstring capacityStr,
    Reliability::NodeDeactivationIntent::Enum deactivationIntent,
    Reliability::NodeDeactivationStatus::Enum deactivationStatus
    )
{
    NodeDescription::DomainId fdId = fdPath.empty() ?
        NodeDescription::DomainId() : Uri(*Reliability::LoadBalancingComponent::Constants::FaultDomainIdScheme, L"", fdPath).Segments;

    std::map<std::wstring, unsigned int> capacities = CreateCapacities(capacityStr);

    //add fdPath and ud as implicit properties
    std::map<std::wstring, std::wstring> nodePropertiesWithImplicitProperties;

    if (!fdPath.empty())
    {
        Uri fdUri = Uri(*Reliability::LoadBalancingComponent::Constants::FaultDomainIdScheme, L"", fdPath);
        nodePropertiesWithImplicitProperties.insert(std::make_pair(*Reliability::LoadBalancingComponent::Constants::ImplicitFaultDomainId, fdUri.ToString()));
    }

    return NodeDescription(CreateNodeInstance(nodeId, 0), true, deactivationIntent, deactivationStatus,
        std::move(nodePropertiesWithImplicitProperties), std::move(fdId), std::move(ud), std::map<std::wstring, unsigned int>(), std::move(capacities));
}

ServicePackageDescription PlacementAndLoadBalancingUnitTest::CreateServicePackageDescription(
    ServiceModel::ServicePackageIdentifier servicePackageIdentifier,
    double cpuCores,
    unsigned int memoryInBytes,
    std::vector<std::wstring>&& codePackages)
{
    std::map<std::wstring, double> requiredResources;

    if (cpuCores != 0 || memoryInBytes != 0)
    {
        requiredResources.insert(std::make_pair(ServiceModel::Constants::SystemMetricNameCpuCores, cpuCores));
        requiredResources.insert(std::make_pair(ServiceModel::Constants::SystemMetricNameMemoryInMB, memoryInBytes));
    }

    return ServicePackageDescription(ServiceModel::ServicePackageIdentifier(servicePackageIdentifier), std::move(requiredResources), std::move(codePackages));
}

ServicePackageDescription PlacementAndLoadBalancingUnitTest::CreateServicePackageDescription(
    std::wstring servicePackageName,
    std::wstring appTypeName,
    std::wstring applicationName,
    double cpuCores,
    unsigned int memoryInBytes,
    ServiceModel::ServicePackageIdentifier & spId,
    std::vector<std::wstring>&& codePackages)
{
    spId = ServiceModel::ServicePackageIdentifier(ServiceModel::ApplicationIdentifier(appTypeName, 0), servicePackageName);

    return CreateServicePackageDescription(ServiceModel::ServicePackageIdentifier(spId), cpuCores, memoryInBytes, std::move(codePackages));
}

ServiceDescription PlacementAndLoadBalancingUnitTest::CreateServiceDescriptionWithServicePackage(
    std::wstring serviceName,
    std::wstring serviceTypeName,
    bool isStateful,
    ServiceModel::ServicePackageIdentifier & spId,
    std::vector<Reliability::LoadBalancingComponent::ServiceMetric> && metrics,
    bool isSharedServicePackage,
    std::wstring appName,
    std::wstring placementConstraint)
{
    auto servicePackageKind = ServiceModel::ServicePackageActivationMode::SharedProcess;
    if (!isSharedServicePackage)
    {
        servicePackageKind = ServiceModel::ServicePackageActivationMode::ExclusiveProcess;
    }
    if (appName == L"" && PLBConfig::GetConfig().UseAppGroupsInBoost)
    {
        return ServiceDescription(
            std::move(std::wstring(serviceName)),
            std::move(std::wstring(serviceTypeName)),
            std::wstring(L"fabric:/NastyApplication314"),
            isStateful,
            std::wstring(placementConstraint),
            std::wstring(L""),
            true,
            std::move(metrics),
            FABRIC_MOVE_COST_LOW,
            false,
            0,
            4,
            true,
            ServiceModel::ServicePackageIdentifier(spId),
            servicePackageKind);
    }
    else
    {
        return ServiceDescription(
            std::move(std::wstring(serviceName)),
            std::move(std::wstring(serviceTypeName)),
            std::wstring(appName),
            isStateful,
            std::wstring(placementConstraint),
            std::wstring(L""),
            true,
            std::move(metrics),
            FABRIC_MOVE_COST_LOW,
            false,
            0,
            4,
            true,
            ServiceModel::ServicePackageIdentifier(spId),
            servicePackageKind);
    }
}

ServiceDescription PlacementAndLoadBalancingUnitTest::CreateServiceDescription(
    std::wstring serviceName,
    std::wstring serviceTypeName,
    bool isStateful,
    std::vector<ServiceMetric> && metrics,
    unsigned int defaultMoveCost,
    bool onEveryNode,
    int targetReplicaSetSize,
    bool hasPersistedState,
    ServiceModel::ServicePackageIdentifier spId,
    bool isShared)
{
    auto servicePackageKind = ServiceModel::ServicePackageActivationMode::SharedProcess;
    if (!isShared)
    {
        servicePackageKind = ServiceModel::ServicePackageActivationMode::ExclusiveProcess;
    }
    if (PLBConfig::GetConfig().UseAppGroupsInBoost)
    {
        return ServiceDescription(
            std::move(serviceName),
            std::move(serviceTypeName),
            std::wstring(L"fabric:/NastyApplication314"),
            isStateful,
            std::wstring(L""),
            std::wstring(L""),
            true,
            std::move(metrics),
            defaultMoveCost,
            onEveryNode,
            0,
            targetReplicaSetSize,
            hasPersistedState,
            ServiceModel::ServicePackageIdentifier(spId),
            servicePackageKind);
    }
    else
    {
        return ServiceDescription(
            std::move(serviceName),
            std::move(serviceTypeName),
            std::wstring(L""),
            isStateful,
            std::wstring(L""),
            std::wstring(L""),
            true,
            std::move(metrics),
            defaultMoveCost,
            onEveryNode,
            0,
            targetReplicaSetSize,
            hasPersistedState,
            ServiceModel::ServicePackageIdentifier(spId),
            servicePackageKind);
    }
}

ServiceDescription PlacementAndLoadBalancingUnitTest::CreateServiceDescriptionWithPartitionAndReplicaCount(std::wstring serviceName, std::wstring serviceTypeName, bool isStateful, int partitionCount, int replicaCount, std::vector<ServiceMetric> && metrics)
{
    if (PLBConfig::GetConfig().UseAppGroupsInBoost)
    {
        return ServiceDescription(std::move(serviceName), std::move(serviceTypeName), std::wstring(L"fabric:/NastyApplication314"), isStateful, std::wstring(L""), std::wstring(L""), true, std::move(metrics), FABRIC_MOVE_COST_LOW, false, partitionCount, replicaCount);
    }
    else
    {
        return ServiceDescription(std::move(serviceName), std::move(serviceTypeName), std::wstring(L""), isStateful, std::wstring(L""), std::wstring(L""), true, std::move(metrics), FABRIC_MOVE_COST_LOW, false, partitionCount, replicaCount);
    }
}

ServiceDescription PlacementAndLoadBalancingUnitTest::CreateServiceDescriptionWithAffinity(
    std::wstring serviceName,
    std::wstring serviceTypeName,
    bool isStateful,
    std::wstring affinitizedService,
    std::vector<ServiceMetric> && metrics,
    bool onEveryNode,
    int targetReplicaSetSize,
    bool hasPersistedState,
    bool allignedAffinity,
    ServiceModel::ServicePackageIdentifier spId,
    bool isShared)
{
    auto servicePackageKind = ServiceModel::ServicePackageActivationMode::SharedProcess;
    if (!isShared)
    {
        servicePackageKind = ServiceModel::ServicePackageActivationMode::ExclusiveProcess;
    }
    if (PLBConfig::GetConfig().UseAppGroupsInBoost)
    {
        return ServiceDescription(
            std::move(serviceName),
            std::move(serviceTypeName),
            std::wstring(L"fabric:/NastyApplication314"),
            isStateful,
            std::wstring(L""),
            std::move(affinitizedService),
            allignedAffinity,
            std::move(metrics),
            FABRIC_MOVE_COST_LOW,
            onEveryNode,
            0,
            targetReplicaSetSize,
            hasPersistedState,
            ServiceModel::ServicePackageIdentifier(spId),
            servicePackageKind);
    }
    else
    {
        return ServiceDescription(
            std::move(serviceName),
            std::move(serviceTypeName),
            std::wstring(L""),
            isStateful,
            std::wstring(L""),
            std::move(affinitizedService),
            allignedAffinity,
            std::move(metrics),
            FABRIC_MOVE_COST_LOW,
            onEveryNode,
            0,
            targetReplicaSetSize,
            hasPersistedState,
            ServiceModel::ServicePackageIdentifier(spId),
            servicePackageKind);
    }
}

ServiceDescription PlacementAndLoadBalancingUnitTest::CreateServiceDescriptionWithAffinityWithEmptyApplication(std::wstring serviceName, std::wstring serviceTypeName, bool isStateful, std::wstring affinitizedService, std::vector<ServiceMetric> && metrics)
{
    return ServiceDescription(std::move(serviceName), std::move(serviceTypeName), std::wstring(L""), isStateful, std::wstring(L""), std::move(affinitizedService), true, std::move(metrics), FABRIC_MOVE_COST_LOW, false);
}
ServiceDescription PlacementAndLoadBalancingUnitTest::CreateServiceDescriptionWithAffinityAndApplication(std::wstring serviceName, std::wstring serviceTypeName, bool isStateful,std::wstring applicationName, std::wstring affinitizedService, std::vector<ServiceMetric> && metrics)
{
    return ServiceDescription(std::move(serviceName), std::move(serviceTypeName), std::move(applicationName), isStateful, std::wstring(L""), std::move(affinitizedService), true, std::move(metrics), FABRIC_MOVE_COST_LOW, false);
}

ServiceDescription PlacementAndLoadBalancingUnitTest::CreateServiceDescriptionWithNonAlignedAffinity(
    std::wstring serviceName,
    std::wstring serviceTypeName,
    bool isStateful,
    std::wstring affinitizedService,
    std::vector<ServiceMetric> && metrics)
{
    if (PLBConfig::GetConfig().UseAppGroupsInBoost)
    {
        return ServiceDescription(std::move(serviceName), std::move(serviceTypeName), std::wstring(L"fabric:/NastyApplication314"), isStateful, std::wstring(L""), std::move(affinitizedService), false, std::move(metrics), FABRIC_MOVE_COST_LOW, false);
    }
    else
    {
        return ServiceDescription(std::move(serviceName), std::move(serviceTypeName), std::wstring(L""), isStateful, std::wstring(L""), std::move(affinitizedService), false, std::move(metrics), FABRIC_MOVE_COST_LOW, false);
    }
}

std::size_t PlacementAndLoadBalancingUnitTest::NumberOfDomains(std::vector<std::set<std::wstring>> const& metricNameSetVector)
{
    if (metricNameSetVector.size() < 2)
    {
        return metricNameSetVector.size();
    }
    std::set<std::wstring> metrics;
    std::set<std::wstring> applicationMetrics;
    std::map<std::wstring, int> metricDomainMap;
    std::map<int, std::set<std::wstring>> domainMetricMap;
    int currentNewDomain = 0;
    for (auto metricSet : metricNameSetVector)
    {
        std::set<int> domainIdsToBeMerged;
        //add metrics in that domain
        std::set<std::wstring> allMetricsToMerge(metricSet.begin(), metricSet.end());

        for (auto metricName : metricSet)
        {
            metrics.insert(metricName);
            if (metricDomainMap.find(metricName) != metricDomainMap.end())
            {
                domainIdsToBeMerged.insert(metricDomainMap[metricName]);
            }
        }

        // add all metrics to related domain if any
        for (int domainId : domainIdsToBeMerged)
        {
            auto domainMetricSet = domainMetricMap[domainId];
            allMetricsToMerge.insert(domainMetricSet.begin(), domainMetricSet.end());
            domainMetricMap.erase(domainMetricMap.find(domainId));
        }

        // update all metrics to a new domain
        for (auto metricName : allMetricsToMerge)
        {
            metricDomainMap[metricName] = currentNewDomain;
        }

        if (!allMetricsToMerge.empty())
        {
            domainMetricMap[currentNewDomain] = std::move(allMetricsToMerge);
        }
        currentNewDomain++;
    }

    return domainMetricMap.size();
}

ServiceDescription PlacementAndLoadBalancingUnitTest::CreateServiceDescriptionWithConstraint(
    std::wstring serviceName,
    std::wstring serviceTypeName,
    bool isStateful,
    std::wstring placementConstraint,
    std::vector<ServiceMetric> && metrics,
    bool isOnEveryNode,
    int targetReplicaSetSize)
{
    if (PLBConfig::GetConfig().UseAppGroupsInBoost)
    {
        return ServiceDescription(
            std::move(serviceName),
            std::move(serviceTypeName),
            std::wstring(L"fabric:/NastyApplication314"),
            isStateful,
            std::move(placementConstraint),
            std::wstring(L""),
            true,
            std::move(metrics),
            FABRIC_MOVE_COST_LOW,
            isOnEveryNode,
            0,
            targetReplicaSetSize,
            true);
    }
    else
    {
        return ServiceDescription(
            std::move(serviceName),
            std::move(serviceTypeName),
            std::wstring(L""),
            isStateful,
            std::move(placementConstraint),
            std::wstring(L""),
            true,
            std::move(metrics),
            FABRIC_MOVE_COST_LOW,
            isOnEveryNode,
            0,
            targetReplicaSetSize,
            true);
    }
}

ServiceDescription PlacementAndLoadBalancingUnitTest::CreateServiceDescriptionWithApplication(
    std::wstring serviceName,
    std::wstring serviceTypeName,
    std::wstring applicationName,
    bool isStateful,
    std::vector<ServiceMetric> && metrics,
    ServiceModel::ServicePackageIdentifier servicePackageIdentifier,
    bool isShared,
    int partitionCount)
{
    auto servicePackageKind = ServiceModel::ServicePackageActivationMode::SharedProcess;
    if (!isShared)
    {
        servicePackageKind = ServiceModel::ServicePackageActivationMode::ExclusiveProcess;
    }
    return ServiceDescription(std::move(serviceName), std::move(serviceTypeName), std::move(applicationName), isStateful, std::wstring(L""), std::wstring(L""),
        true, std::move(metrics), FABRIC_MOVE_COST_LOW, false, partitionCount, 0, true,
        ServiceModel::ServicePackageIdentifier(servicePackageIdentifier), servicePackageKind);
}

ServiceDescription PlacementAndLoadBalancingUnitTest::CreateServiceDescriptionWithEmptyApplication(
std::wstring serviceName,
std::wstring serviceTypeName,
bool isStateful,
std::vector<ServiceMetric> && metrics)
{
    return ServiceDescription(std::move(serviceName), std::move(serviceTypeName), std::wstring(L""), isStateful, std::wstring(L""), std::wstring(L""), true, std::move(metrics), FABRIC_MOVE_COST_LOW, false);
}

std::vector<Reliability::ServiceScalingPolicyDescription> PlacementAndLoadBalancingUnitTest::CreateAutoScalingPolicyForPartition(
    std::wstring metricName,
    double lowerLoadThreshold,
    double upperLoadThreshold,
    unsigned int scaleIntervalInSeconds,
    long minInstanceCount,
    long maxInstanceCount,
    long scaleIncrement)
{
    std::vector<Reliability::ServiceScalingPolicyDescription> result;
    Reliability::ScalingMechanismSPtr mechanism = std::make_shared<Reliability::InstanceCountScalingMechanism>(minInstanceCount, maxInstanceCount, scaleIncrement);
    Reliability::ScalingTriggerSPtr trigger = std::make_shared<Reliability::AveragePartitionLoadScalingTrigger>(metricName, lowerLoadThreshold, upperLoadThreshold, scaleIntervalInSeconds);
    result.push_back(Reliability::ServiceScalingPolicyDescription(trigger, mechanism));
    return result;
}

std::vector<Reliability::ServiceScalingPolicyDescription> PlacementAndLoadBalancingUnitTest::CreateAutoScalingPolicyForService(
    std::wstring metricName,
    double lowerLoadThreshold,
    double upperLoadThreshold,
    unsigned int scaleIntervalInSeconds,
    long minPartitionCount,
    long maxPartitionCount,
    long scaleIncrement,
    bool useOnlyPrimaryLoad)
{
    std::vector<Reliability::ServiceScalingPolicyDescription> result;
    Reliability::ScalingMechanismSPtr mechanism = std::make_shared<Reliability::AddRemoveIncrementalNamedPartitionScalingMechanism>(minPartitionCount, maxPartitionCount, scaleIncrement);
    Reliability::ScalingTriggerSPtr trigger = std::make_shared<Reliability::AverageServiceLoadScalingTrigger>(metricName, lowerLoadThreshold, upperLoadThreshold, scaleIntervalInSeconds, useOnlyPrimaryLoad);
    result.push_back(Reliability::ServiceScalingPolicyDescription(trigger, mechanism));
    return result;
}

ServiceDescription PlacementAndLoadBalancingUnitTest::CreateServiceDescriptionWithAutoscalingPolicy(
    std::wstring serviceName,
    std::wstring serviceTypeName,
    bool isStateful,
    int targetReplicaSetSize,
    std::vector<Reliability::ServiceScalingPolicyDescription> && scalingPolicies,
    std::vector<ServiceMetric> && metrics,
    int partitionCount)
{
    if (PLBConfig::GetConfig().UseAppGroupsInBoost)
    {
        return ServiceDescription(
            std::move(serviceName),
            std::move(serviceTypeName),
            std::wstring(L"fabric:/NastyApplication314"),
            isStateful,
            std::wstring(L""),
            std::wstring(L""),
            true,
            std::move(metrics),
            FABRIC_MOVE_COST_LOW,
            false,
            partitionCount,
            targetReplicaSetSize,
            true,
            ServiceModel::ServicePackageIdentifier(),
            ServiceModel::ServicePackageActivationMode::ExclusiveProcess,
            0,
            std::move(scalingPolicies));
    }
    else
    {
        return ServiceDescription(
            std::move(serviceName),
            std::move(serviceTypeName),
            std::wstring(L""),
            isStateful,
            std::wstring(L""),
            std::wstring(L""),
            true,
            std::move(metrics),
            FABRIC_MOVE_COST_LOW,
            false,
            partitionCount,
            targetReplicaSetSize,
            true,
            ServiceModel::ServicePackageIdentifier(),
            ServiceModel::ServicePackageActivationMode::ExclusiveProcess,
            0,
            std::move(scalingPolicies));
    }
}

ApplicationDescription PlacementAndLoadBalancingUnitTest::CreateApplicationDescriptionWithCapacities(
    std::wstring applicationName,
    int scaleoutCount,
    std::map<std::wstring, ApplicationCapacitiesDescription> && capacities,
    std::vector<ServicePackageDescription> servicePackages,
    std::wstring appTypeName)
{
    std::map<ServiceModel::ServicePackageIdentifier, ServicePackageDescription> packageMap;

    ServiceModel::ApplicationIdentifier appId(appTypeName, 0);
    for (auto const& sp : servicePackages)
    {
        ServiceModel::ServicePackageIdentifier spId(appId, sp.Name);
        packageMap.insert(std::make_pair(spId, sp));
    }

    return ApplicationDescription(std::move(applicationName), std::move(capacities), 0, scaleoutCount, std::move(packageMap));
}

ApplicationDescription PlacementAndLoadBalancingUnitTest::CreateApplicationDescriptionWithCapacities(
    std::wstring applicationName,
    int minimalCount,
    int scaleoutCount,
    std::map<std::wstring, ApplicationCapacitiesDescription> && capacities,
    bool isUpgradeInProgress,
    std::set<std::wstring> && completedUDs)
{
    return ApplicationDescription(
        std::move(applicationName),
        std::move(capacities),
        minimalCount,
        scaleoutCount,
        std::move(std::map<ServiceModel::ServicePackageIdentifier, ServicePackageDescription>()),
        std::move(std::map<ServiceModel::ServicePackageIdentifier, ServicePackageDescription>()),
        isUpgradeInProgress,
        std::move(completedUDs));
}

ApplicationDescription PlacementAndLoadBalancingUnitTest::CreateApplicationWithServicePackages(
    std::wstring appTypeName,
    std::wstring appName,
    std::vector<ServicePackageDescription> servicePackages,
    std::vector<ServicePackageDescription> servicePackagesUpgrading)
{
    std::map<ServiceModel::ServicePackageIdentifier, ServicePackageDescription> packageMap1;

    ServiceModel::ApplicationIdentifier appId(appTypeName, 0);
    for (auto const& sp : servicePackages)
    {
        ServiceModel::ServicePackageIdentifier spId(appId, sp.Name);
        packageMap1.insert(std::make_pair(spId, sp));
    }

    std::map<ServiceModel::ServicePackageIdentifier, ServicePackageDescription> packageMap2;
    for (auto const& sp : servicePackagesUpgrading)
    {
        ServiceModel::ServicePackageIdentifier spId(appId, sp.Name);
        packageMap2.insert(std::make_pair(spId, sp));
    }

    bool isUpgrading = false;
    if (packageMap2.size() > 0)
    {
        isUpgrading = true;
    }
    return ApplicationDescription(std::move(appName), std::map<std::wstring, ApplicationCapacitiesDescription>(), 0, 0, std::move(packageMap1), std::move(packageMap2), isUpgrading, std::set<std::wstring> (), appId);
}

ApplicationDescription PlacementAndLoadBalancingUnitTest::CreateApplicationWithServicePackagesAndCapacity(
    std::wstring appTypeName,
    std::wstring appName,
    int minimumCount,
    int scaleoutCount,
    std::map<std::wstring, ApplicationCapacitiesDescription> && capacities,
    std::vector<ServicePackageDescription> servicePackages,
    std::vector<ServicePackageDescription> servicePackagesUpgrading)
{
    std::map<ServiceModel::ServicePackageIdentifier, ServicePackageDescription> packageMap1;

    ServiceModel::ApplicationIdentifier appId(appTypeName, 0);
    for (auto const& sp : servicePackages)
    {
        ServiceModel::ServicePackageIdentifier spId(appId, sp.Name);
        packageMap1.insert(std::make_pair(spId, sp));
    }

    std::map<ServiceModel::ServicePackageIdentifier, ServicePackageDescription> packageMap2;
    for (auto const& sp : servicePackagesUpgrading)
    {
        ServiceModel::ServicePackageIdentifier spId(appId, sp.Name);
        packageMap2.insert(std::make_pair(spId, sp));
    }

    bool isUpgrading = false;
    if (packageMap2.size() > 0)
    {
        isUpgrading = true;
    }
    return ApplicationDescription(std::move(appName), std::move(capacities), minimumCount, scaleoutCount, std::move(packageMap1), std::move(packageMap2), isUpgrading, std::set<std::wstring>(), appId);
}

void PlacementAndLoadBalancingUnitTest::VerifyPLBAction(Reliability::LoadBalancingComponent::PlacementAndLoadBalancing & plb, std::wstring const& action, std::wstring const & metricName)
{
    ServiceModel::ClusterLoadInformationQueryResult loadInformationResult;
    ErrorCode retValue = plb.GetClusterLoadInformationQueryResult(loadInformationResult);
    expect(ErrorCodeValue::Success == retValue.ReadValue()) << fatal;
    for (auto loadMetricInfo : loadInformationResult.LoadMetric)
    {
        if (loadMetricInfo.Name == metricName || metricName == L"")
        {
            if (loadMetricInfo.Action == action) return;
        }
    }
    expect(false) << Common::formatString("{0}", wformatString("No Match for action {0}", action).c_str()) << fatal;
}

void PlacementAndLoadBalancingUnitTest::GetClusterLoadMetricInformation(
    Reliability::LoadBalancingComponent::PlacementAndLoadBalancing & plb,
    ServiceModel::LoadMetricInformation& loadMetricInfo,
    std::wstring metricName)
{
    ServiceModel::ClusterLoadInformationQueryResult queryResult;
    ErrorCode result = plb.GetClusterLoadInformationQueryResult(queryResult);
    expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;

    for (auto itMetric = queryResult.LoadMetric.begin(); itMetric != queryResult.LoadMetric.end(); ++itMetric)
    {
        if (itMetric->Name == metricName)
        {
            loadMetricInfo = *itMetric;
            return;
        }
    }

    expect(false) << "Metric is not present in the result, fail the test" << fatal;
}

void PlacementAndLoadBalancingUnitTest::GetNodeLoadMetricInformation(
    Reliability::LoadBalancingComponent::PlacementAndLoadBalancing & plb,
    ServiceModel::NodeLoadMetricInformation& nodeLoadMetricInfo,
    int nodeIndex,
    std::wstring const& metricName)
{
    ServiceModel::NodeLoadInformationQueryResult queryResult;
    ErrorCode retValue = plb.GetNodeLoadInformationQueryResult(CreateNodeId(nodeIndex), queryResult);
    expect(ErrorCodeValue::Success == retValue.ReadValue()) << fatal;

    for (auto itMetric = queryResult.NodeLoadMetricInformation.begin(); itMetric != queryResult.NodeLoadMetricInformation.end(); ++itMetric)
    {
        if (itMetric->Name == metricName)
        {
            nodeLoadMetricInfo =  *itMetric;
            return;
        }
    }

    expect(false) << "Metric is not present in the result, fail the test" << fatal;
}

void PlacementAndLoadBalancingUnitTest::VerifyCapacity(
    ServiceModel::ClusterLoadInformationQueryResult & queryResult,
    std::wstring metricName,
    unsigned int expectedValue)
{
    for (auto itMetric = queryResult.LoadMetric.begin(); itMetric != queryResult.LoadMetric.end(); ++itMetric)
    {
        if (itMetric->Name == metricName)
        {
            expect(itMetric->ClusterCapacity == expectedValue) << fatal;
            return;
        }
    }

    expect(false) << "Metric is not present in the result, fail the test" << fatal;
}

void PlacementAndLoadBalancingUnitTest::VerifyLoad(
    ServiceModel::ClusterLoadInformationQueryResult & queryResult,
    std::wstring metricName,
    unsigned int expectedValue)
{
    for (auto itMetric = queryResult.LoadMetric.begin(); itMetric != queryResult.LoadMetric.end(); ++itMetric)
    {
        if (itMetric->Name == metricName)
        {
            expect(itMetric->ClusterLoad == expectedValue) << fatal;
            return;
        }
    }

    expect(false) << "Metric is not present in the result, fail the test" << fatal;
}

void PlacementAndLoadBalancingUnitTest::VerifyLoad(
    ServiceModel::ClusterLoadInformationQueryResult & queryResult,
    std::wstring metricName,
    unsigned int expectedValue,
    bool expectedIsCapacityViolation)
{
    for (auto itMetric : queryResult.LoadMetric)
    {
        if (itMetric.Name == metricName)
        {
            expect(itMetric.ClusterLoad == expectedValue) << fatal;
            expect(itMetric.IsClusterCapacityViolation == expectedIsCapacityViolation) << fatal;
            return;
        }
    }

    expect(false) << "Metric is not present in the result, fail the test" << fatal;
}

void PlacementAndLoadBalancingUnitTest::VerifyClusterLoadDouble(
    ServiceModel::ClusterLoadInformationQueryResult & queryResult,
    std::wstring metricName,
    unsigned int expectedValue,
    double expectedValueD,
    unsigned int expectedCapacity,
    unsigned int expectedRemaining,
    double expectedRemainingD,
    bool expectedIsCapacityViolation)
{
    for (auto itMetric : queryResult.LoadMetric)
    {
        if (itMetric.Name == metricName)
        {
            expect(itMetric.ClusterLoad == expectedValue) << fatal;
            expect(itMetric.RemainingUnbufferedCapacity == expectedRemaining) << fatal;
            expect(itMetric.ClusterCapacity == expectedCapacity) << fatal;
            expect(itMetric.IsClusterCapacityViolation == expectedIsCapacityViolation) << fatal;
            double diff = abs(expectedValueD - itMetric.CurrentClusterLoad);
            expect(diff < 0.000001) << fatal;
            diff = abs(expectedRemainingD - itMetric.ClusterCapacityRemaining);
            expect(diff < 0.000001) << fatal;
            return;
        }
    }

    expect(false) << "Metric is not present in the result, fail the test" << fatal;
}

void PlacementAndLoadBalancingUnitTest::VerifyNodeLoadQuery(
    Reliability::LoadBalancingComponent::PlacementAndLoadBalancing & plb,
    int nodeIndex,
    std::wstring const& metricName,
    std::vector<unsigned int> const & expectedValues,
    bool metricMustBePresent)
{
    ServiceModel::NodeLoadInformationQueryResult queryResult;
    ErrorCode retValue = plb.GetNodeLoadInformationQueryResult(CreateNodeId(nodeIndex), queryResult);
    expect(ErrorCodeValue::Success == retValue.ReadValue()) << fatal;

    for (auto itMetric = queryResult.NodeLoadMetricInformation.begin(); itMetric != queryResult.NodeLoadMetricInformation.end(); ++itMetric)
    {
        if (itMetric->Name == metricName)
        {
            for (unsigned int expected : expectedValues)
            {
                if (itMetric->NodeLoad == expected)
                {
                    return;
                }
            }
            expect(false) << Common::formatString("{0}", wformatString("Metric load for metric {0} ({1}) on node {2} does not match any of the expected values ({3})",
                metricName,
                itMetric->NodeLoad,
                nodeIndex,
                expectedValues
                ).c_str()) << fatal;
        }
    }
    if (metricMustBePresent)
    {
        expect(false) << Common::formatString("{0}", wformatString("Metric {0} is not present in the result for node {1}",
            metricName,
            nodeIndex).c_str()) << fatal;
    }
}

void PlacementAndLoadBalancingUnitTest::VerifyNodeLoadQuery(
    Reliability::LoadBalancingComponent::PlacementAndLoadBalancing & plb,
    int nodeIndex,
    std::wstring const& metricName,
    unsigned int expectedValue,
    bool metricMustBePresent)
{
    std::vector<unsigned int> expectedValues;
    expectedValues.push_back(expectedValue);
    VerifyNodeLoadQuery(plb, nodeIndex, metricName, expectedValues, metricMustBePresent);
}

void PlacementAndLoadBalancingUnitTest::VerifyNodeLoadQueryWithDoubleValues(
    Reliability::LoadBalancingComponent::PlacementAndLoadBalancing & plb,
    int nodeIndex,
    std::wstring const& metricName,
    unsigned int expectedValue,
    double expectedValueD,
    unsigned int remainingCapacity,
    double remainingCapacityD)
{
    ServiceModel::NodeLoadInformationQueryResult queryResult;
    ErrorCode retValue = plb.GetNodeLoadInformationQueryResult(CreateNodeId(nodeIndex), queryResult);
    expect(ErrorCodeValue::Success == retValue.ReadValue()) << fatal;

    for (auto itMetric = queryResult.NodeLoadMetricInformation.begin(); itMetric != queryResult.NodeLoadMetricInformation.end(); ++itMetric)
    {
        if (itMetric->Name == metricName)
        {
            expect(itMetric->NodeLoad == expectedValue) << fatal;
            expect(itMetric->NodeRemainingCapacity == remainingCapacity) << fatal;
            double diff = abs(itMetric->CurrentNodeLoad - expectedValueD);
            expect(diff < 0.000001) << fatal;
            diff = abs(itMetric->NodeCapacityRemaining - remainingCapacityD);
            expect(diff < 0.000001) << fatal;
            return;
        }
    }
    expect(false) << Common::formatString("{0}", wformatString("Metric {0} is not present in the result for node {1}",
        metricName,
        nodeIndex).c_str()) << fatal;
}

void PlacementAndLoadBalancingUnitTest::VerifyNodeCapacity(
    Reliability::LoadBalancingComponent::PlacementAndLoadBalancing & plb,
    int nodeIndex,
    std::wstring const& metricName,
    unsigned int expectedValue)
{
    ServiceModel::NodeLoadInformationQueryResult queryResult;
    ErrorCode retValue = plb.GetNodeLoadInformationQueryResult(CreateNodeId(nodeIndex), queryResult);
    expect(ErrorCodeValue::Success == retValue.ReadValue()) << fatal;

    for (auto itMetric = queryResult.NodeLoadMetricInformation.begin(); itMetric != queryResult.NodeLoadMetricInformation.end(); ++itMetric)
    {
        if (itMetric->Name == metricName)
        {
            if (itMetric->NodeCapacity == expectedValue)
            {
                return;
            }

            expect(false) << Common::formatString("{0}", wformatString("Metric capacity for metric {0} ({1}) on node {2} does not match the expected value ({3})",
                metricName,
                itMetric->NodeLoad,
                nodeIndex,
                expectedValue
            ).c_str()) << fatal;
        }
    }

    expect(false) << Common::formatString("{0}", wformatString("Metric {0} is not present in the result for node {1}",
        metricName,
        nodeIndex).c_str()) << fatal;

}

void PlacementAndLoadBalancingUnitTest::VerifyApplicationLoadQuery(
    ServiceModel::ApplicationLoadInformationQueryResult queryResult,
    std::wstring metricName,
    unsigned int expectedValue)
{
    for (auto metricResult : queryResult.ApplicationLoadMetricInformation)
    {
        if (metricResult.Name == metricName)
        {
            expect(metricResult.ApplicationLoad == expectedValue) << fatal;
            return;
        }
    }
    expect(false) << "Metric is not present in the result, fail the test" << fatal;
}
