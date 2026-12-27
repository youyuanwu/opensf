module;

#include "Reliability/Failover/ra/Infrastructure.EventTypes.h"
#include "Reliability/Failover/ra/ProxyEventSource.h"
#include "Reliability/Failover/ra/Diagnostics.EventWriterImpl.h"

export module opensf.failover.ra.events;

export namespace Reliability::ReconfigurationAgentComponent
{
    using ::Reliability::ReconfigurationAgentComponent::RAPEventSource;
    namespace Infrastructure
    {
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::RAEventSource;
    }
    namespace Diagnostics
    {
        using ::Reliability::ReconfigurationAgentComponent::Diagnostics::EventWriterImpl;
        using ::Reliability::ReconfigurationAgentComponent::Diagnostics::IEventData;
    }
}
