#include "KtlTrackedMutex.h"

import std;

void ktl::TrackedMutex::lock()
{
    mutex_.lock();
    owner_.store(std::this_thread::get_id(), std::memory_order_relaxed);
}

bool ktl::TrackedMutex::try_lock()
{
    if (owned_by_current_thread() || !mutex_.try_lock()) { return false; }
    owner_.store(std::this_thread::get_id(), std::memory_order_relaxed);
    return true;
}

void ktl::TrackedMutex::unlock()
{
    owner_.store({}, std::memory_order_relaxed);
    mutex_.unlock();
}

bool ktl::TrackedMutex::owned_by_current_thread() const noexcept
{
    return owner_.load(std::memory_order_relaxed) == std::this_thread::get_id();
}
