#pragma once

#include <condition_variable>
#include <deque>
#include <expected>
#include <mutex>
#include <optional>
#include <system_error>
#include <variant>
#include <ktl.h>
#include "KxmDevice.h"

namespace ktl
{
    struct StopWorker {};

    struct IoCompletion
    {
        std::uintptr_t Key;
        IoRequest* Request;
        std::uint32_t Bytes;
        std::uint32_t Error = 0;
    };

    using Completion = std::variant<KThreadPool::WorkItem*, IoCompletion, StopWorker>;

    namespace kxm
    {
        // A failed I/O is still a dequeued event. Only a failed wait has no event.
        std::expected<IoCompletion, std::error_code> Take(void* device, void* port, std::uint32_t timeout);
        std::error_code Post(void* device, void* port, std::uint32_t bytes, std::uintptr_t key, IoRequest* request);
    }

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

    class CompletionQueue final
    {
    public:
        bool Open(std::uint32_t workers);
        ~CompletionQueue();
        bool Bind(void* file, void* registration);
        bool RegisterWorker();
        void UnregisterWorker();
        bool Post(KThreadPool::WorkItem& work);
        bool StopWorker();
        Completion Take();

    private:
        KxmDevice device_;
        std::optional<UserCompletionQueue> local_;
        void* driver_ = nullptr;
        std::uint32_t workers_ = 0;
    };
}
