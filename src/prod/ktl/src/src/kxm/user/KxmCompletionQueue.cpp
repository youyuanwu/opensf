#include "KxmCompletionQueue.h"
#include "KXMApi.h"

import std;

namespace ktl
{
    bool CompletionQueue::Open(std::uint32_t workers)
    {
        workers_ = workers;
        if (device_.Get() == KXM_USER_EMULATION_FD)
        {
            try { local_.emplace(); }
            catch (std::bad_alloc const&) { return false; }
            catch (std::system_error const&) { return false; }
            return true;
        }
        driver_ = KXMCreateIoCompletionPort(device_.Get(), KXM_INVALID_HANDLE_VALUE, nullptr, 0, workers);
        return driver_ && driver_ != KXM_INVALID_HANDLE_VALUE;
    }

    CompletionQueue::~CompletionQueue()
    {
        if (driver_ && driver_ != KXM_INVALID_HANDLE_VALUE)
        {
            KInvariant(KXMCloseIoCompletionPort(device_.Get(), driver_));
        }
    }

    bool CompletionQueue::Bind(void* file, void* registration)
    {
        auto port = local_ ? &*local_ : driver_;
        return KXMCreateIoCompletionPort(device_.Get(), file, port,
            reinterpret_cast<std::uintptr_t>(registration), workers_) == port;
    }

    bool CompletionQueue::RegisterWorker()
    {
        return local_ || KXMRegisterCompletionThread(device_.Get(), driver_);
    }

    void CompletionQueue::UnregisterWorker()
    {
        if (!local_) { KXMUnregisterCompletionThread(device_.Get(), driver_); }
    }

    bool CompletionQueue::Post(KThreadPool::WorkItem& work)
    {
        if (local_) { return local_->Post(&work); }
        return !kxm::Post(device_.Get(), driver_, 0, reinterpret_cast<std::uintptr_t>(&work), nullptr);
    }

    bool CompletionQueue::StopWorker()
    {
        if (local_) { return local_->Post(ktl::StopWorker{}); }
        return !kxm::Post(device_.Get(), driver_, 0, 0, nullptr);
    }

    Completion CompletionQueue::Take()
    {
        if (local_) { return local_->Take(); }

        // Only the driver encodes work and shutdown in the key of a null request.
        auto io = kxm::Take(device_.Get(), driver_, UINT32_MAX);
        KInvariant(io.has_value());
        if (io->Request) { return *io; }
        KInvariant(!io->Error);
        if (!io->Key) { return ktl::StopWorker{}; }
        return reinterpret_cast<KThreadPool::WorkItem*>(io->Key);
    }
}
