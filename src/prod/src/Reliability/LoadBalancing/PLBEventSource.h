// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Common/TraceEventWriter.h"
#include "Hasher.h"
#include "TraceHelperFwd.h"

namespace Common { class ErrorCode; }
namespace Federation { struct NodeId; }

namespace Reliability
{
    struct PlbMovementIgnoredReasons;
    namespace LoadBalancingComponent
    {
        class Application;
        class ApplicationDescription;
        class ApplicationEntry;
        class ApplicationLoad;
        class AutoScaleStatistics;
        template<typename T> class BoundedSet;
        class DecisionToken;
        class DefragStatistics;
        class FailoverUnitDescription;
        namespace FailoverUnitMovementType { class Trace; }
        class LoadBalancingDomainEntry;
        class NodeDescription;
        class NodeEntry;
        class PartitionEntry;
        class Placement;
        class PlacementReplica;
        struct PLBSchedulerAction;
        namespace PLBSchedulerActionType { class Trace; }
        class RGStatistics;
        class SearchInsight;
        class Service;
        class ServiceDescription;
        class ServiceDomainSchedulerStageDiagnostics;
        class ServiceEntry;
        class ServicePackageDescription;
        class ServicePackageNode;
        class ServiceType;
        class ServiceTypeDescription;
        class ViolationList;

        class PLBEventSource;
        PLBEventSource const & GetPLBTrace();

        class PLBEventSource
        {
        public:

            DECLARE_STRUCTURED_TRACE(UpdateFailoverUnit, Common::Guid, FailoverUnitDescription, int, bool);
            DECLARE_STRUCTURED_TRACE(UpdateFailoverUnitDeleted, Common::Guid);
            DECLARE_STRUCTURED_TRACE(UpdateNode, Federation::NodeId, NodeDescription);
            DECLARE_STRUCTURED_TRACE(UpdateServiceType, std::wstring, ServiceTypeDescription);
            DECLARE_STRUCTURED_TRACE(UpdateServiceTypeDeleted, std::wstring);
            DECLARE_STRUCTURED_TRACE(UpdateService, std::wstring, ServiceDescription);
            DECLARE_STRUCTURED_TRACE(SkipServiceUpdate, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(UpdateServiceDeleted, std::wstring);
            DECLARE_STRUCTURED_TRACE(UpdateLoadOrMoveCost, Common::Guid, int, std::wstring, unsigned int);
            DECLARE_STRUCTURED_TRACE(IgnoreLoadOrMoveCostFUNotExist, Common::Guid);
            DECLARE_STRUCTURED_TRACE(IgnoreLoadInvalidMetric, Common::Guid, std::wstring, std::wstring, unsigned int);
            DECLARE_STRUCTURED_TRACE(IgnoreLoadInvalidMetricOnNode, Common::Guid, std::wstring, std::wstring, unsigned int, Federation::NodeId);
            DECLARE_STRUCTURED_TRACE(UpdateMovementEnabled, bool, bool);
            DECLARE_STRUCTURED_TRACE(PLBSkipObjectDisposed);
            DECLARE_STRUCTURED_TRACE(PLBSkipEmpty);
            DECLARE_STRUCTURED_TRACE(PLBSkipNoActionNeeded);
            DECLARE_STRUCTURED_TRACE(PLBStart, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, int);
            DECLARE_STRUCTURED_TRACE(PLBEnd, int, std::int64_t, std::int64_t);
            DECLARE_STRUCTURED_TRACE(PLBDomainStart, std::wstring, PLBSchedulerAction, std::int64_t, std::int64_t, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t, double, size_t, size_t);
            DECLARE_STRUCTURED_TRACE(PLBDomainEnd, std::wstring, int, PLBSchedulerAction, double, double, std::int64_t);
            DECLARE_STRUCTURED_TRACE(PLBDomainInterrupted, std::wstring, PLBSchedulerAction, std::int64_t);
            DECLARE_STRUCTURED_TRACE(PLBDomainSkip, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(SchedulerActionSkip, std::wstring, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(PLBConstruct, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_STRUCTURED_TRACE(PLBDispose);
            DECLARE_STRUCTURED_TRACE(Searcher, std::wstring);
            DECLARE_STRUCTURED_TRACE(PLBDump, std::uint16_t, std::wstring);
            DECLARE_STRUCTURED_TRACE(PLAGenerate);
            DECLARE_STRUCTURED_TRACE(PLAEmpty);
            DECLARE_STRUCTURED_TRACE(AffinityChainDetected, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(AddServiceDomain, std::wstring);
            DECLARE_STRUCTURED_TRACE(AddServiceToServiceDomain, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(DeleteServiceFromServiceDomain, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(DeleteServiceDomain, std::wstring);
            DECLARE_STRUCTURED_TRACE(MergeServiceDomain, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(PlacementConstraintParsingError, std::wstring);
            DECLARE_STRUCTURED_TRACE(PlacementConstraintEvaluationError, Federation::NodeId, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(PlacementRecord, std::uint16_t, std::wstring, std::vector<LoadBalancingDomainEntry>, std::wstring, std::vector<NodeEntry>, std::wstring, std::vector<ServiceEntry>, std::wstring, std::vector<PartitionEntry>, std::vector<ApplicationEntry>);
            DECLARE_STRUCTURED_TRACE(PlacementDump, std::wstring, Placement);
            DECLARE_STRUCTURED_TRACE(SearcherUnsuccessfulPlacement, size_t, size_t, BoundedSet<PlacementReplica const*>);
            DECLARE_STRUCTURED_TRACE(SearcherConstraintViolationFound, ViolationList);
            DECLARE_STRUCTURED_TRACE(SearcherConstraintViolationPartiallyCorrected, ViolationList);
            DECLARE_STRUCTURED_TRACE(SearcherConstraintViolationNotCorrected, ViolationList);
            DECLARE_STRUCTURED_TRACE(SearcherScoreImprovementNotAccepted, double, double, double, double);
            DECLARE_STRUCTURED_TRACE(NodeLoads, std::wstring, TraceLoadsVector<std::uint64_t, Node, ServiceDomainMetric, std::vector<Node>>);
            DECLARE_STRUCTURED_TRACE(PLBPeriodicalTrace, TraceVectorDescriptions<Node, NodeDescription>, TraceDescriptions<std::uint64_t, Application, ApplicationDescription, Uint64UnorderedMap<Application>>, TraceDescriptions<std::wstring, ServiceType, ServiceTypeDescription>, TraceDescriptions<int, const Service*, ServiceDescription>);
            DECLARE_STRUCTURED_TRACE(SimulatedAnnealingStatistics, Common::Guid, size_t, double, double, double, double);
            DECLARE_STRUCTURED_TRACE(SimulatedAnnealingStarted, size_t, std::wstring);
            DECLARE_STRUCTURED_TRACE(InsufficientResourcesDetected, std::wstring, std::wstring, std::int64_t, std::int64_t, std::int64_t, double, std::int64_t);
            DECLARE_STRUCTURED_TRACE(SplitServiceDomainStart, std::wstring, size_t);
            DECLARE_STRUCTURED_TRACE(SplitServiceDomainEnd, std::wstring, size_t);
            DECLARE_STRUCTURED_TRACE(SnapshotStart);
            DECLARE_STRUCTURED_TRACE(SnapshotEnd, std::int64_t);
            DECLARE_STRUCTURED_TRACE(SearchForUpgradeUnsucess, Common::Guid, std::wstring);
            DECLARE_STRUCTURED_TRACE(Scheduler, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(FailoverUnitNotFound, Common::Guid);
            DECLARE_STRUCTURED_TRACE(FailoverUnitNotStable, Common::Guid);
            DECLARE_STRUCTURED_TRACE(ReplicaInInvalidState, Common::Guid);
            DECLARE_STRUCTURED_TRACE(ReplicaNotFound, Common::Guid, std::wstring, Federation::NodeId);
            DECLARE_STRUCTURED_TRACE(CurrentPrimaryNotMatch, Federation::NodeId, Federation::NodeId);
            DECLARE_STRUCTURED_TRACE(SearchForUpgradeFlagIgnored, Common::Guid, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(SearchForUpgradePartitionIgnored, BoundedSet<Common::Guid>, std::wstring);
            DECLARE_STRUCTURED_TRACE(MetricDoesNotHaveThreshold, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(PLBNotReady);
            DECLARE_STRUCTURED_TRACE(SearcherUnsuccessfulSwapPrimary, BoundedSet<PlacementReplica const*>, bool);
            DECLARE_STRUCTURED_TRACE(UpdateMoveCost, Common::Guid, std::wstring, unsigned int);
            DECLARE_STRUCTURED_TRACE(IgnoreInvalidMoveCost, Common::Guid, std::wstring, unsigned int);
            DECLARE_STRUCTURED_TRACE(UpdateLoad, Common::Guid, std::wstring, std::wstring, unsigned int);
            DECLARE_STRUCTURED_TRACE(UpdateLoadOnNode, Common::Guid, std::wstring, std::wstring, unsigned int, Federation::NodeId);
            DECLARE_STRUCTURED_TRACE(UnplacedReplica, Common::Guid, std::wstring, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(OperationIgnored, Common::Guid, PlbMovementIgnoredReasons, Common::Guid);
            DECLARE_STRUCTURED_TRACE(OperationIgnoredQuery, Common::Guid, PlbMovementIgnoredReasons, Common::Guid);
            DECLARE_STRUCTURED_TRACE(PLBPrepareStart);
            DECLARE_STRUCTURED_TRACE(PLBPrepareEnd, std::int64_t);
            DECLARE_STRUCTURED_TRACE(ResetPartitionLoadStart, Common::Guid);
            DECLARE_STRUCTURED_TRACE(ResetPartitionLoadEnd, Common::Guid, Common::ErrorCode);
            DECLARE_STRUCTURED_TRACE(ConstraintKeyUndefined, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(ToggleVerboseServicePlacementHealthReporting, bool);
            DECLARE_STRUCTURED_TRACE(ResourceBalancerEvent, Common::Guid, Common::Guid, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(UpdateServiceDomainId, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(UnplacedReplicaDetails, Common::Guid, std::wstring, std::wstring, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(UnplacedPartition, Common::Guid, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(UnswappableUpgradePartition, Common::Guid, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(UnswappableUpgradePartitionDetails, Common::Guid, std::wstring, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(HealthReportingFailure, Common::ErrorCode);
            DECLARE_STRUCTURED_TRACE(UpdateApplication, std::wstring, ApplicationDescription);
            DECLARE_STRUCTURED_TRACE(DeleteApplication, std::wstring, ApplicationDescription);
            DECLARE_STRUCTURED_TRACE(AddApplicationToServiceDomain, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(ChangeApplicationServiceDomain, std::wstring, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(NotFoundInAppPartitionsMap, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(PLBRefreshTiming, std::uint64_t, std::uint64_t, std::uint64_t, std::uint64_t, std::uint64_t, std::uint64_t, std::uint64_t, std::uint64_t);
            DECLARE_STRUCTURED_TRACE(PLBProcessPendingUpdates, size_t, std::uint64_t);
            DECLARE_STRUCTURED_TRACE(UnfixableConstraintViolation, Common::Guid, std::wstring, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(UnfixableConstraintViolationDetails, Common::Guid, std::wstring, std::wstring, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(ResourceBalancerEventDiscarded, Common::Guid, PLBSchedulerAction, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(ApplicationLoads, std::wstring, TraceLoads<std::uint64_t, Application, ApplicationLoad, Uint64UnorderedMap<Application>, Uint64UnorderedMap<ApplicationLoad>>);
            DECLARE_STRUCTURED_TRACE(MoveReplicaOrInstance, std::wstring);
            DECLARE_STRUCTURED_TRACE(PrimaryNodeNotFound, Common::Guid);
            DECLARE_STRUCTURED_TRACE(PlacementReplicaDiffError, Common::Guid, int);
            DECLARE_STRUCTURED_TRACE(PlacementCreatorServiceNotFound, Common::Guid, std::wstring);
            DECLARE_STRUCTURED_TRACE(ServiceTypeNotFound, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(ServiceDomainNotFound, std::wstring);
            DECLARE_STRUCTURED_TRACE(InternalError, std::wstring);
            DECLARE_STRUCTURED_TRACE(InsufficientResourceForApplicationUpdate, std::wstring, ApplicationDescription, std::wstring, std::int64_t, std::int64_t, std::int64_t, std::int64_t);
            DECLARE_STRUCTURED_TRACE(SchedulerAction, std::wstring, Common::Guid, std::wstring, ServiceDomainSchedulerStageDiagnostics);
            DECLARE_STRUCTURED_TRACE(Decision, Common::Guid, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(Operation, Common::Guid, Common::Guid, PLBSchedulerActionType::Trace, FailoverUnitMovementType::Trace, std::wstring, Federation::NodeId, Federation::NodeId);
            DECLARE_STRUCTURED_TRACE(OperationQuery, Common::Guid, Common::Guid, PLBSchedulerActionType::Trace, FailoverUnitMovementType::Trace, std::wstring, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(DecisionToken1, std::uint16_t, Common::Guid, std::int32_t, bool, bool, bool, bool, bool, bool);
            DECLARE_STRUCTURED_TRACE(DecisionToken2, std::uint16_t, bool, bool, bool, bool, bool, bool, bool, bool, bool, bool);
            DECLARE_STRUCTURED_TRACE(DecisionToken0, std::uint16_t, DecisionToken);
            DECLARE_STRUCTURED_TRACE(DecisionToken, DecisionToken);
            DECLARE_STRUCTURED_TRACE(OperationDiscarded, Common::Guid, Common::Guid, PLBSchedulerAction, std::wstring, std::wstring, Federation::NodeId, Federation::NodeId);
            DECLARE_STRUCTURED_TRACE(ApplicationNotFound, std::wstring, std::uint64_t, std::wstring);
            DECLARE_STRUCTURED_TRACE(UnplacedReplicaInUpgrade, Common::Guid, std::wstring, std::wstring, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(UnplacedReplicaInUpgradeDetails, Common::Guid, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring);
            DECLARE_STRUCTURED_TRACE(UpdateUpgradeCompletedUDs, std::wstring, bool, std::wstring);
            DECLARE_STRUCTURED_TRACE(DefragMetricInfoStart, TraceDefragMetricInfo);
            DECLARE_STRUCTURED_TRACE(BalancingMetricInfoStart, TraceAllBalancingMetricInfo);
            DECLARE_STRUCTURED_TRACE(DefragMetricInfoEnd, TraceDefragMetricInfo);
            DECLARE_STRUCTURED_TRACE(BalancingMetricInfoEnd, TraceAllBalancingMetricInfo);
            DECLARE_STRUCTURED_TRACE(InconsistentReplicaLoad, Federation::NodeId, Common::Guid, std::wstring, std::wstring, std::wstring, unsigned int, unsigned int);
            DECLARE_STRUCTURED_TRACE(ConstraintFixDiagnosticsFailed, Common::Guid);
            DECLARE_STRUCTURED_TRACE(UpdateServicePackage, std::wstring, ServicePackageDescription);
            DECLARE_STRUCTURED_TRACE(DeleteServicePackage, std::wstring);
            DECLARE_STRUCTURED_TRACE(ServicePackageInsufficientResourceUpgrade, Federation::NodeId, std::wstring, std::int64_t, std::int64_t, std::int64_t, ServicePackageDescription, ServicePackageNode);
            DECLARE_STRUCTURED_TRACE(ApplicationInRGChange, ApplicationDescription);
            DECLARE_STRUCTURED_TRACE(ParentServiceMultipleParitions, ServiceDescription);
            DECLARE_STRUCTURED_TRACE(MergingApplicationLoad, std::wstring, std::uint64_t, std::wstring);
            DECLARE_STRUCTURED_TRACE(TrackingProposedMovementsEnd, std::uint64_t);
            DECLARE_STRUCTURED_TRACE(PLBSearchInsight, SearchInsight);
            DECLARE_STRUCTURED_TRACE(SearcherBatchPlacement, size_t, int);
            DECLARE_STRUCTURED_TRACE(DetailedSimulatedAnnealingStatistic, size_t, std::wstring);
            DECLARE_STRUCTURED_TRACE(ResourceGovernanceStatistics, RGStatistics);
            DECLARE_STRUCTURED_TRACE(AutoScalingStatistics, AutoScaleStatistics);
            DECLARE_STRUCTURED_TRACE(AutoScalingRepartitionFailed, std::uint64_t, Common::ErrorCode);
            DECLARE_STRUCTURED_TRACE(AutoScaler, std::wstring);
            DECLARE_STRUCTURED_TRACE(DefragmentationStatistics, DefragStatistics);
            DECLARE_STRUCTURED_TRACE(AvailableImagesFromNode, std::wstring);
            DECLARE_STRUCTURED_TRACE(UpdateNodeImages, std::wstring);
            DECLARE_STRUCTURED_TRACE(InvalidAutoScaleMinCount, std::wstring);

            PLBEventSource(Common::TraceTaskCodes::Enum taskCode);
        };
    }
}
