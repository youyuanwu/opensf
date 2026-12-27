module;

#include "Reliability/Failover/fm/ManagerTypes.h"
#include "Reliability/Failover/fm/TimedRequestReceiverContext.h"

export module opensf.failover.fm.manager;

export namespace Reliability::FailoverManagerComponent
{
    using ::Reliability::FailoverManagerComponent::FailoverManager;
    using ::Reliability::FailoverManagerComponent::FailoverManagerSPtr;
    using ::Reliability::FailoverManagerComponent::TimedRequestReceiverContext;
}
