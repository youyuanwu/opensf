module;

#include "Reliability/Failover/NotificationTypes.h"

export module opensf.failover.notifications;

export namespace Reliability
{
    using ::Reliability::CachedServiceTableEntry;
    using ::Reliability::CachedServiceTableEntrySPtr;
    using ::Reliability::MatchedServiceTableEntry;
    using ::Reliability::OwnerSPtr;
    using ::Reliability::ServiceTableEntry;
    using ::Reliability::ServiceTableEntryNotification;
    using ::Reliability::ServiceTableEntryNotificationSPtr;
    using ::Reliability::ServiceTableEntrySPtr;
}
