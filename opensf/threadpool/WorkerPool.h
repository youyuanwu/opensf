#pragma once

#include <functional>
#include <memory>

namespace opensf
{
    class worker_pool
    {
    public:
        // A zero limit leaves concurrency uncapped. A zero initial count selects
        // the hardware-based default, still subject to a nonzero limit.
        explicit worker_pool(unsigned limit, unsigned initial = 0);

        // Drains accepted callbacks and joins the workers. The owner must stop
        // submitting first and must not destroy the pool from its own callback.
        ~worker_pool();

        // Never runs inline. Only the overflow queue is FIFO; callbacks can
        // start and finish out of submission order.
        void post(std::function<void()> callback);

        // Lowering the limit lets running callbacks finish. The minimum controls
        // retained worker capacity, not how many callbacks may run at once.
        void set_limit(unsigned limit);
        bool set_minimum(unsigned minimum);

    private:
        struct impl;
        std::unique_ptr<impl> impl_;
    };

    worker_pool & common_worker_pool();
}
