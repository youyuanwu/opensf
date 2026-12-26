set( LINUX_SOURCES
  ../Accumulator.cpp
  ../AccumulatorWithMinMax.cpp
  ../AffinityConstraint.cpp
  ../Application.cpp
  ../ApplicationCapacitiesDescription.cpp
  ../ApplicationCapacityConstraint.cpp
  ../ApplicationDescription.cpp
  ../ApplicationEntry.cpp
  ../ApplicationLoad.cpp
  ../ApplicationNodeCount.cpp
  ../ApplicationNodeLoads.cpp
  ../ApplicationReservedLoads.cpp
  ../ApplicationPlacement.cpp
  ../ApplicationTotalLoad.cpp
  ../AutoScaleStatistics.cpp
  ../AutoScaler.cpp
  ../BalanceChecker.cpp
  ../BalanceCheckerCreator.cpp
  ../BoundedSet.cpp
  ../CandidateSolution.cpp
  ../Checker.cpp
  ../DiagnosticsDataStructures.cpp
  ../DynamicNodeLoadSet.cpp
  ../DynamicBitSet.cpp
  ../FailoverUnit.cpp
  ../FailoverUnitDescription.cpp
  ../FailoverUnitMovementType.cpp
  ../FailoverUnitMovement.cpp
  ../FaultDomainConstraint.cpp
  ../IConstraint.cpp
  ../IntervalCounter.cpp
  ../IPlacementAndLoadBalancing.cpp
  ../IViolation.cpp
  ../LoadBalancingDomainEntry.cpp
  ../LoadBalancing.PerformanceCounters.cpp
  ../LoadEntry.cpp
  ../Metric.cpp
  ../MetricGraph.cpp
  ../Movement.cpp
  ../MovePlan.cpp
  ../Node.cpp
  ../NodeCapacityConstraint.cpp
  ../NodeDescription.cpp
  ../NodeBlockListConstraint.cpp
  ../NodeEntry.cpp
  ../NodeMetrics.cpp
  ../NodeSet.cpp
  ../PartitionClosure.cpp
  ../PartitionDomainStructure.cpp
  ../PartitionEntry.cpp
  ../PartitionPlacement.cpp
  ../Placement.cpp
  ../PlacementCreator.cpp
  ../PlacementAndLoadBalancing.cpp
  ../PlacementAndLoadBalancingTestHelper.cpp
  ../PlacementReplica.cpp
  ../PLBFailoverUnitDescriptionFlags.cpp
  ../PLBScheduler.cpp
  ../PLBSchedulerActionType.cpp
  ../PLBSchedulerAction.cpp
  ../PLBStatistics.cpp
  ../PreferredLocationConstraint.cpp
  ../RandomDistribution.cpp
  ../ReplicaExclusionConstraint.cpp
  ../ReplicaPlacement.cpp
  ../ReplicaSet.cpp
  ../ReservationLoad.cpp
  ../ScaleoutCountConstraint.cpp
  ../Score.cpp
  ../Searcher.cpp
  ../Service.cpp
  ../ServiceDescription.cpp
  ../ServiceDomain.cpp
  ../ServiceDomainLocalMetric.cpp
  ../ServiceDomainMetric.cpp
  ../ServicePackageNode.cpp
  ../ServiceEntry.cpp
  ../ServiceMetric.cpp
  ../ServiceType.cpp
  ../ServiceTypeDescription.cpp
  ../Snapshot.cpp
  ../SearchInsight.cpp
  ../SystemState.cpp
  ../TempSolution.cpp
  ../TimedCounter.cpp
  ../tracehelpers.cpp
  ../ViolationList.cpp
  ../PLBDiagnostics.cpp
  ../DiagnosticSubspace.cpp
  ../ServicePackageEntry.cpp
  ../ServicePackagePlacement.cpp
  ../ServicePackageDescription.cpp
  ../ServicePackage.cpp
  ../RGStatistics.cpp
  ../DefragStatistics.cpp
  ../InBuildCountPerNode.cpp
  ../ThrottlingConstraint.cpp
)

include_directories("..")

add_library(objects_LoadBalancing OBJECT ${LINUX_SOURCES})

add_precompiled_header(objects_LoadBalancing ../stdafx.h)
if(BUILD_SF_NATIVE)
    set(plb_modules "${CMAKE_SOURCE_DIR}/opensf/modules/loadbalancing")
    set(plb_interfaces
        "${plb_modules}/constraints.cppm"
        "${plb_modules}/counters.cppm"
        "${plb_modules}/descriptions.cppm"
        "${plb_modules}/entries.cppm"
        "${plb_modules}/metrics.cppm")
    set_property(TARGET objects_LoadBalancing PROPERTY CXX_COMPILER_LAUNCHER "")
    target_sources(objects_LoadBalancing PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules" FILES ${plb_interfaces})
    target_link_libraries(objects_LoadBalancing PRIVATE SfLoadBalancingModules)
    set(plb_maps
        ../ApplicationNodeCount.cpp
        ../ApplicationNodeLoads.cpp
        ../ApplicationPlacement.cpp
        ../ApplicationReservedLoads.cpp
        ../ApplicationTotalLoad.cpp
        ../InBuildCountPerNode.cpp
        ../NodeMetrics.cpp
        ../PartitionDomainStructure.cpp
        ../PartitionPlacement.cpp
        ../ReplicaPlacement.cpp
        ../ReplicaSet.cpp
        ../ServicePackagePlacement.cpp)
    set(plb_entries
        ../BoundedSet.cpp
        ../DiagnosticSubspace.cpp
        ../DynamicNodeLoadSet.cpp
        ../IViolation.cpp
        ../LoadBalancingDomainEntry.cpp
        ../Movement.cpp
        ../NodeEntry.cpp
        ../PartitionEntry.cpp
        ../PlacementReplica.cpp
        ../SearchInsight.cpp
        ../ServiceDomainMetric.cpp
        ../ServiceEntry.cpp
        ../ServicePackageEntry.cpp)
    set(plb_constraints
        ../AffinityConstraint.cpp
        ../ApplicationCapacityConstraint.cpp
        ../CandidateSolution.cpp
        ../FaultDomainConstraint.cpp
        ../IConstraint.cpp
        ../NodeBlockListConstraint.cpp
        ../NodeCapacityConstraint.cpp
        ../NodeSet.cpp
        ../PreferredLocationConstraint.cpp
        ../ReplicaExclusionConstraint.cpp
        ../ScaleoutCountConstraint.cpp
        ../Score.cpp
        ../TempSolution.cpp
        ../ThrottlingConstraint.cpp
        ../ViolationList.cpp)
    set_source_files_properties(${plb_interfaces} ${plb_maps} ${plb_entries} ${plb_constraints}
        ../Accumulator.cpp
        ../AccumulatorWithMinMax.cpp
        ../Application.cpp
        ../ApplicationCapacitiesDescription.cpp
        ../ApplicationDescription.cpp
        ../DynamicBitSet.cpp
        ../FailoverUnitDescription.cpp
        ../FailoverUnitMovement.cpp
        ../FailoverUnitMovementType.cpp
        ../IntervalCounter.cpp
        ../LoadBalancing.PerformanceCounters.cpp
        ../LoadEntry.cpp
        ../Metric.cpp
        ../Node.cpp
        ../NodeDescription.cpp
        ../PLBFailoverUnitDescriptionFlags.cpp
        ../PLBSchedulerAction.cpp
        ../PLBSchedulerActionType.cpp
        ../RandomDistribution.cpp
        ../ReservationLoad.cpp
        ../ServiceDescription.cpp
        ../ServiceDomainLocalMetric.cpp
        ../ServiceMetric.cpp
        ../ServicePackage.cpp
        ../ServicePackageDescription.cpp
        ../ServicePackageNode.cpp
        ../ServiceType.cpp
        ../ServiceTypeDescription.cpp
        ../TimedCounter.cpp
        PROPERTIES CXX_SCAN_FOR_MODULES ON SKIP_PRECOMPILE_HEADERS ON)
    set_source_files_properties("${plb_modules}/constraints.cppm" "${plb_modules}/counters.cppm"
        "${plb_modules}/descriptions.cppm" "${plb_modules}/metrics.cppm"
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
endif()

add_library(${lib_LoadBalancing} STATIC $<TARGET_OBJECTS:objects_LoadBalancing>)

target_link_libraries( ${lib_LoadBalancing}
    ${lib_LoadBalancingCommon}
    )

set_target_properties(${lib_LoadBalancing} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

