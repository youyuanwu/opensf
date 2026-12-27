#include "WorkerPool.h"

import std;
import opensf.stdexec;

namespace opensf
{
    struct worker_pool::impl
    {
        using callback = std::function<void()>;
        using pool = exec::static_thread_pool;

        // stdexec pools have fixed sizes. Grow and retire whole pools, tracking
        // each worker as either an idle slot or an active callback runner.
        struct slot
        {
            pool * workers;
            unsigned index;
        };

        explicit impl(unsigned limit, unsigned initial) : limit_(limit)
        {
            // Each process can have both Common and KTL pools. Cap their initial
            // sizes instead of targeting one worker per two CPUs in each pool.
            if (!initial) { initial = std::clamp(std::thread::hardware_concurrency(), 4u, 16u); }
            minimum_ = limit ? std::min(initial, limit) : initial;
            grow(minimum_);
            monitor_ = std::jthread([this] { monitor(); });
        }

        ~impl()
        {
            {
                std::unique_lock lock(mutex_);
                changed_.wait(lock, [this] { return !active_ && pending_.empty(); });
                stopping_ = true;
            }
            changed_.notify_all();
            monitor_.join();
        }

        void grow(unsigned count)
        {
            idle_.reserve(active_ + idle_.size() + count);
            auto & workers = pools_.emplace_back(std::make_unique<pool>(count));
            for (unsigned i = 0; i < count; ++i) { idle_.push_back({workers.get(), i}); }
        }

        // Called with mutex_ held. A runner can take the next queued callback
        // without another scheduler submission or releasing its concurrency slot.
        void schedule(callback work)
        {
            auto worker = idle_.back();
            auto scheduler = worker.workers->get_scheduler_on_thread(worker.index);
            exec::start_detached(stdexec::schedule(scheduler) | stdexec::then(
                [this, worker, work = std::move(work)]() mutable
                {
                    for (;;)
                    {
                        work();
                        // Captured objects may post work from their destructors.
                        work = {};
                        std::lock_guard lock(mutex_);
                        if (pending_.empty() || (limit_ && active_ > limit_))
                        {
                            idle_.push_back(worker);
                            if (--active_ == 0) { changed_.notify_all(); }
                            return;
                        }
                        work = std::move(pending_.front());
                        pending_.pop_front();
                        ++progress_;
                    }
                }));
            idle_.pop_back();
            ++active_;
        }

        void dispatch()
        {
            while (!pending_.empty() && !idle_.empty() && (!limit_ || active_ < limit_))
            {
                schedule(std::move(pending_.front()));
                pending_.pop_front();
            }
        }

        void monitor()
        {
            std::unique_lock lock(mutex_);
            while (!stopping_)
            {
                if (!active_ && idle_.size() > minimum_)
                {
                    if (!changed_.wait_for(lock, std::chrono::seconds(30), [this] { return stopping_ || active_; }))
                    {
                        while (!stopping_ && !active_ && idle_.size() - pools_.back()->available_parallelism() >= minimum_)
                        {
                            std::erase_if(idle_, [this](slot s) { return s.workers == pools_.back().get(); });
                            auto retired = std::move(pools_.back());
                            pools_.pop_back();
                            // Joining a worker can run thread-local destructors that post more work.
                            lock.unlock();
                            retired.reset();
                            lock.lock();
                        }
                    }
                    continue;
                }
                if (pending_.empty() || (limit_ && active_ >= limit_))
                {
                    changed_.wait(lock);
                    continue;
                }

                // Recover from workers blocking on completions queued to this pool.
                // Unlike the old hill-climbing scheduler, this does not tune for
                // throughput: even a deep backlog can stay at the initial size
                // if workers keep taking callbacks during each sampling interval.
                auto previous = progress_;
                if (changed_.wait_for(lock, std::chrono::milliseconds(100)) == std::cv_status::timeout &&
                    previous == progress_ && !pending_.empty() && (!limit_ || active_ < limit_))
                {
                    auto count = std::min<unsigned>(active_, 16);
                    if (limit_) { count = std::min(count, limit_ - active_); }
                    try
                    {
                        grow(count);
                    }
                    catch (std::system_error const &)
                    {
                        continue; // OS thread limit: keep queued work for existing workers.
                    }
                    dispatch();
                }
            }
        }

        std::mutex mutex_;
        std::condition_variable changed_;
        unsigned limit_;
        unsigned minimum_;
        unsigned active_ = 0;
        std::uint64_t progress_ = 0;
        bool stopping_ = false;
        std::deque<callback> pending_;
        std::vector<slot> idle_;
        std::vector<std::unique_ptr<pool>> pools_;
        std::jthread monitor_;
    };

    worker_pool::worker_pool(unsigned limit, unsigned initial) : impl_(std::make_unique<impl>(limit, initial)) {}
    worker_pool::~worker_pool() = default;

    void worker_pool::post(std::function<void()> callback)
    {
        auto & state = *impl_;
        std::lock_guard lock(state.mutex_);
        if (!state.idle_.empty() && (!state.limit_ || state.active_ < state.limit_))
        {
            state.schedule(std::move(callback));
        }
        else
        {
            state.pending_.push_back(std::move(callback));
            if (state.pending_.size() == 1) { state.changed_.notify_all(); }
        }
    }

    void worker_pool::set_limit(unsigned limit)
    {
        auto & state = *impl_;
        std::lock_guard lock(state.mutex_);
        state.limit_ = limit;
        state.dispatch();
        state.changed_.notify_all();
    }

    bool worker_pool::set_minimum(unsigned minimum)
    {
        auto & state = *impl_;
        std::lock_guard lock(state.mutex_);
        if (!minimum || (state.limit_ && minimum > state.limit_)) { return false; }
        auto capacity = state.active_ + state.idle_.size();
        if (minimum > capacity) { state.grow(minimum - capacity); }
        state.minimum_ = minimum;
        state.dispatch();
        state.changed_.notify_all();
        return true;
    }
}
