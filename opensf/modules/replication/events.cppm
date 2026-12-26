module;

#include <FabricTypes.h>
#include "Common/TraceEventWriter.h"

#include "Reliability/Replication/OperationQueueEventSource.h"
#include "Reliability/Replication/ReplicatorEventSource.h"

export module opensf.replication.events;

export namespace Reliability::ReplicationComponent
{
    using ::Reliability::ReplicationComponent::OperationQueueEventSource;
    using ::Reliability::ReplicationComponent::ReplicatorEventSource;
}
