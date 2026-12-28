#include "WorkerPool.h"
#include "Common/Global.h"
#include "Common/ComponentConfig.h"
#include "Transport/TransportConfig.h"

opensf::worker_pool & opensf::common_worker_pool()
{
    // Timers and shutdown callbacks can still post during static teardown.
    static auto pool = []
    {
        auto & config = Transport::TransportConfig::GetConfig();
        auto workers = Common::make_global<worker_pool>(config.ThreadThrottle);
        config.ThreadThrottleEntry.AddHandler([p = workers.get()](Common::EventArgs const &)
        {
            p->set_limit(Transport::TransportConfig::GetConfig().ThreadThrottle);
        });
        return workers;
    }();
    return *pool;
}
