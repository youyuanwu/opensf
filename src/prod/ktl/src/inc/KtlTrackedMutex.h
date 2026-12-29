#pragma once

#include <atomic>
#include <mutex>
#include <thread>

namespace ktl
{
    // Only for invariants that must verify the calling thread owns the lock.
    class TrackedMutex
    {
    public:
        void lock();
        bool try_lock();
        void unlock();
        bool owned_by_current_thread() const noexcept;

    private:
        std::mutex mutex_;
        std::atomic<std::thread::id> owner_{};
    };
}
