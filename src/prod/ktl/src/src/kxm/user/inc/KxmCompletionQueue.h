#pragma once

#include <condition_variable>
#include <deque>
#include <mutex>
#include <variant>
#include <ktl.h>

namespace ktl
{
    struct StopWorker {};

    struct IoCompletion
    {
        ULONG_PTR Key;
        OVERLAPPED* Request;
        DWORD Bytes;
        DWORD Error = NO_ERROR;
    };

    using Completion = std::variant<KThreadPool::WorkItem*, IoCompletion, StopWorker>;

    class UserCompletionQueue final
    {
    public:
        bool Post(Completion message)
        {
            try
            {
                std::lock_guard lock(mutex_);
                messages_.push_back(message);
            }
            catch (std::bad_alloc const&) { return false; }
            ready_.notify_one();
            return true;
        }

        Completion Take()
        {
            std::unique_lock lock(mutex_);
            ready_.wait(lock, [this] { return !messages_.empty(); });
            auto message = messages_.front();
            messages_.pop_front();
            return message;
        }

    private:
        std::condition_variable ready_;
        std::mutex mutex_;
        std::deque<Completion> messages_;
    };
}
