module;

#include "Common/TraceEventWriter.h"

namespace Common
{
    class ActivityDescription;
    class ActivityId;
    class ErrorCode;
    class FabricVersionInstance;
    class VersionRangeCollection;
}
namespace Federation
{
    struct NodeId;
    struct NodeInstance;
}
namespace Naming { class ServiceUpdateDescription; }
namespace ServiceModel
{
    class ApplicationIdentifier;
    class ApplicationUpgradeSpecification;
    class ServicePackageVersionInstance;
    class VersionedServiceTypeIdentifier;
}
namespace Reliability
{
    class ConsistencyUnitDescription;
    class Epoch;
    class FailoverManagerId;
    class FailoverUnitDescription;
    struct FailoverUnitId;
    class FailoverUnitInfo;
    namespace FaultType { class Trace; }
    class GenerationNumber;
    class ReplicaDeactivationInfo;
    class ReplicaDescription;
    class ReplicaInfo;
    class ReplicaUpMessageBody;
    class ServiceDescription;
    class ServiceTypeInfo;
    class UpgradeDescription;
}

#include "ServiceModel/reliability/failover/PartitionId.h"
#include "Reliability/Failover/common/ReliabilityEventSource.h"

export module opensf.failover.events;

export namespace Reliability { using ::Reliability::ReliabilityEventSource; }
