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
  ../PLBEventSource.cpp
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

if(BUILD_SF_NATIVE)
    set(plb_modules "${CMAKE_SOURCE_DIR}/opensf/modules/loadbalancing")
    set(plb_interfaces
        "${plb_modules}/constraints.cppm"
        "${plb_modules}/counters.cppm"
        "${plb_modules}/descriptions.cppm"
        "${plb_modules}/entries.cppm"
        "${plb_modules}/events.cppm"
        "${plb_modules}/metrics.cppm")
    set_property(TARGET objects_LoadBalancing PROPERTY CXX_COMPILER_LAUNCHER "")
    target_sources(objects_LoadBalancing PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules" FILES ${plb_interfaces})
    target_link_libraries(objects_LoadBalancing PRIVATE SfLoadBalancingModules)
    set_property(TARGET objects_LoadBalancing PROPERTY CXX_SCAN_FOR_MODULES ON)
    opensf_import_serialization(
        ../AccumulatorWithMinMax.cpp
        ../Application.cpp
        ../ApplicationDescription.cpp
        ../ApplicationLoad.cpp
        ../DiagnosticsDataStructures.cpp
        ../DynamicNodeLoadSet.cpp
        ../FailoverUnitDescription.cpp
        ../FailoverUnitMovement.cpp
        ../Node.cpp
        ../NodeDescription.cpp
        ../ReservationLoad.cpp
        ../SearchInsight.cpp
        ../ServiceDomainLocalMetric.cpp
        ../ServiceDomainMetric.cpp
        ../ServicePackage.cpp
        ../ServicePackageDescription.cpp
        ../ServiceType.cpp
        ../ServiceTypeDescription.cpp)
    set_source_files_properties("${plb_modules}/constraints.cppm" "${plb_modules}/counters.cppm"
        "${plb_modules}/descriptions.cppm" "${plb_modules}/events.cppm" "${plb_modules}/metrics.cppm"
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
else()
    add_precompiled_header(objects_LoadBalancing ../stdafx.h)
endif()

add_library(${lib_LoadBalancing} STATIC $<TARGET_OBJECTS:objects_LoadBalancing>)

target_link_libraries( ${lib_LoadBalancing}
    ${lib_LoadBalancingCommon}
    )

set_target_properties(${lib_LoadBalancing} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

