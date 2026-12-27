#pragma once

#include <atomic>

namespace opensf::compat
{
    // The caller supplies a null-initialized, pointer-sized slot. Unlike
    // std::call_once, returning false also lets a waiter retry initialization.
    template<class Initialize>
    auto try_once(void * & slot, Initialize initialize) -> decltype(initialize())
    {
        std::atomic_ref state(slot);
        auto const initializing = reinterpret_cast<void *>(1);
        auto const complete = reinterpret_cast<void *>(2);

        for (;;)
        {
            auto current = state.load(std::memory_order_acquire);
            if (current == complete) return true;
            if (current == initializing)
            {
                state.wait(initializing, std::memory_order_relaxed);
                continue;
            }
            if (state.compare_exchange_strong(current, initializing, std::memory_order_acquire)) break;
        }

        decltype(initialize()) success;
        try
        {
            success = initialize();
        }
        catch (...)
        {
            state.store(nullptr, std::memory_order_release);
            state.notify_all();
            throw;
        }

        state.store(success ? complete : nullptr, std::memory_order_release);
        state.notify_all();
        return success;
    }
}
