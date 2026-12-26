module;

#include "Common/TraceEventWriter.h"
#include "Reliability/Failover/FailoverPointers.h"
#include "Reliability/Failover/fm/TraceEnums.h"
#include "Reliability/Failover/fm/PlbApiCallName.h"

namespace Common
{
    class ActivityId;
    struct TraceCorrelatedEventBase;
    class VersionRangeCollection;
}
namespace Federation { struct NodeId; struct NodeInstance; }
namespace Naming { class ServiceUpdateDescription; }
namespace ServiceModel
{
    class ApplicationIdentifier;
    class ServicePackageVersionInstance;
    class ServiceTypeIdentifier;
}
namespace Transport { class MessageId; }
namespace Reliability
{
    class Epoch;
    class FailoverUnitDescription;
    struct FailoverUnitId;
    class FailoverUnitInfo;
    namespace NodeDeactivationIntent { class Trace; }
    class ReplicaListMessageBody;
    class ServiceDescription;
    class ServiceTableUpdateMessageBody;
    class ServiceTypeNotificationReplyMessageBody;
    class ServiceTypeNotificationRequestMessageBody;
    namespace FailoverManagerComponent
    {
        class NodeCounts;
        class NodePeriodicTaskCounts;
        class QueueCounts;
        class ServiceContextCounts;
        class ServiceCounts;
        class ServicePeriodicTaskCounts;
    }
}

#include "Reliability/Failover/fm/BackgroundThreadContext.h"
#include "Reliability/Failover/fm/FailoverUnitCountsContext.h"
#include "Reliability/Failover/fm/EventSource.FailoverUnit.h"
#include "Reliability/Failover/fm/EventSource.Message.h"
#include "Reliability/Failover/fm/EventSource.Node.h"
#include "Reliability/Failover/fm/EventSource.Service.h"
#include "Reliability/Failover/fm/EventSource.h"

export module opensf.failover.fm.events;

export namespace Reliability::FailoverManagerComponent
{
    using ::Reliability::FailoverManagerComponent::EventSource;
    using ::Reliability::FailoverManagerComponent::FTEventSource;
    using ::Reliability::FailoverManagerComponent::MessageEventSource;
    using ::Reliability::FailoverManagerComponent::NodeEventSource;
    using ::Reliability::FailoverManagerComponent::ServiceEventSource;
}
