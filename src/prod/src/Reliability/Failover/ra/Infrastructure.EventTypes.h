#pragma once

#include "Common/TraceEventWriter.h"
#include "Reliability/Failover/FailoverPointers.h"

namespace Common
{
    class ActivityDescription;
    class DateTime;
    class ErrorCode;
    class FabricVersionInstance;
    struct TraceCorrelatedEventBase;
    namespace ApiMonitoring::ApiName { class Trace; }
    namespace ApiMonitoring::InterfaceName { class Trace; }
}
namespace Federation { struct NodeInstance; }
namespace Transport { class MessageId; }
namespace ServiceModel
{
    class ApplicationUpgradeSpecification;
    class FabricUpgradeSpecification;
    class ServicePackageVersionInstance;
    class ServiceTypeIdentifier;
    class VersionedServiceTypeIdentifier;
}
namespace Reliability
{
    class Epoch;
    class FailoverManagerId;
    class FailoverUnitDescription;
    struct FailoverUnitId;
    class FailoverUnitInfo;
    class NodeUpAckMessageBody;
    class ReplicaInfo;
    class ReplicaListMessageBody;
    class ServiceDescription;
    namespace FaultType { class Trace; }
    namespace ReconfigurationResult { class Trace; }
    namespace ReconfigurationType { class Trace; }
    namespace ReplicaLifeCycleState { class Trace; }
    namespace ReplicaRole { class Trace; }
    namespace ServiceTypeUpdateKind { class Trace; }
}
namespace Reliability::ReconfigurationAgentComponent
{
    class FailoverUnitTraceWriter;
    class GenerationState;
    class ProxyErrorCode;
    class ReconfigurationAgentProxyId;
    class ReplicaTraceWriter;
    namespace AccessStatus { class Trace; }
    namespace Diagnostics
    {
        class CommitEntityPerformanceData;
        class ExecuteEntityJobItemListPerformanceData;
        class FilterEntityMapPerformanceData;
        class FMMessageRetryPerformanceData;
        class ReconfigurationPerformanceData;
        class ScheduleEntityPerformanceData;
    }
    namespace FailoverUnitProxyStates { class Trace; }
    namespace Health::ReplicaHealthEvent { class Trace; }
    namespace Hosting::HostingEventName { class Trace; }
    namespace Hosting::TerminateServiceHostReason { class Trace; }
    namespace Infrastructure
    {
        class EntityJobItemTraceInformation;
        namespace JobItemName { class Trace; }
    }
    namespace Node
    {
        class NodeDeactivationInfo;
        struct PendingReplicaUploadTraceData;
        namespace ServiceTypeUpdateResult { class Trace; }
    }
    namespace ProxyActions { class Trace; }
    namespace ProxyActionsListTypes { class Trace; }
    namespace ProxyMessageFlags { class Trace; }
    namespace ReplicaProxyStates { class Trace; }
    namespace Upgrade::UpgradeStateName { class Trace; }
}

#include "ServiceModel/reliability/failover/PartitionId.h"
#include "Reliability/Failover/ra/Infrastructure.EventSource.h"
