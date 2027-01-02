#include "Lease/linux/LeaseTypes.h"

namespace FederationUnitTests
{
    Transport::TransportSecuritySPtr LeaseSecurity(HANDLE application)
    {
        auto driver = LeaseLayerDriverGetContext();
        Common::AcquireReadLock agents(driver->LeaseAgentContextHashTableAccessMutex);
        for (auto agent : driver->LeaseAgentContextHashTable)
        {
            Common::AcquireReadLock applications(agent->Lock);
            for (auto app : agent->LeasingApplicationContextHashTable)
                if (app->Instance == application) return agent->Transport->Security();
        }
        return {};
    }
}
