// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module opensf.ktl.logger.shim;
import std;
import opensf.ktl.trace;

std::mutex      FileObjectTable::gs_CreateStopOverlayManagerLock;
static constexpr wchar_t overlayManagerName[] = L"OVERLAY_MANAGER";
   
ktl::StatusCode FileObjectTable::CreateAndRegisterOverlayManager(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
)
{
    OverlayManager::SPtr overlayManager;
    auto registration = CreateAndRegisterOverlayManagerAsync(Allocator, AllocationTag, overlayManager);
    return registration ? ktl::SyncAwait(registration) : ktl::status::insufficient_resources;
}

ktl::Awaitable<ktl::StatusCode> FileObjectTable::CreateAndRegisterOverlayManagerAsync(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [out] */ OverlayManager::SPtr& Result
)
{
    OverlayManager::SPtr overlayManager;
    KAsyncEvent::WaitContext::SPtr wait;
    auto status = CreateAndRegisterOverlayManagerInternal(Allocator, AllocationTag, overlayManager, wait);
    if (status == ktl::status::object_name_collision)
    {
        status = wait ? co_await ktl::kasync::InplaceStartAwaiter(*wait, nullptr, nullptr) : ktl::status::success;
        if (ktl::status::succeeded(status)) { status = overlayManager->_RegistrationStatus; }
    }
    else if (ktl::status::succeeded(status))
    {
        ktl::kservice::OpenAwaiter::SPtr awaiter;
        status = ktl::kservice::OpenAwaiter::Create(Allocator, AllocationTag, *overlayManager, awaiter);
        if (ktl::status::succeeded(status)) { status = co_await *awaiter; }

        // Only the registering caller publishes the result. Retire a failed
        // generation before waking its waiters so a retry can start immediately.
        {
            std::lock_guard guard(gs_CreateStopOverlayManagerLock);
            overlayManager->_RegistrationStatus = status;
            if (!ktl::status::succeeded(status))
            {
                Allocator.GetKtlSystem().UnregisterGlobalObject(overlayManagerName);
            }
        }
        overlayManager->_OpenWaitEvent.SetEvent();
    }
    else
    {
        co_return status;
    }

    if (ktl::status::succeeded(status))
    {
        Result = std::move(overlayManager);
    }
    else
    {
        overlayManager->DecrementUsageCount();
        KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)overlayManager.RawPtr(), 0);
    }
    co_return status;
}

ktl::StatusCode FileObjectTable::CreateAndRegisterOverlayManagerInternal(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [out] */ OverlayManager::SPtr &OM,
    /* [out] */ KAsyncEvent::WaitContext::SPtr& Wait
)
{
    ktl::StatusCode status = ktl::status::success;
    //
    // Create and register the overlay manager
    //
    KtlLogManager::MemoryThrottleLimits memoryThrottleLimits{};
    KtlLogManager::AcceleratedFlushLimits accelerateFlushLimits;

    //
    // Default memory throttle limits and settings
    //
    memoryThrottleLimits.WriteBufferMemoryPoolMax = KtlLogManager::MemoryThrottleLimits::_DefaultWriteBufferMemoryPoolMax;
    memoryThrottleLimits.WriteBufferMemoryPoolMin = KtlLogManager::MemoryThrottleLimits::_DefaultWriteBufferMemoryPoolMin;
    memoryThrottleLimits.WriteBufferMemoryPoolPerStream = KtlLogManager::MemoryThrottleLimits::_DefaultWriteBufferMemoryPoolPerStream;
    memoryThrottleLimits.PinnedMemoryLimit = KtlLogManager::MemoryThrottleLimits::_DefaultPinnedMemoryLimit;
    memoryThrottleLimits.PeriodicFlushTimeInSec = KtlLogManager::MemoryThrottleLimits::_DefaultPeriodicFlushTimeInSec;
    memoryThrottleLimits.PeriodicTimerIntervalInSec = KtlLogManager::MemoryThrottleLimits::_DefaultPeriodicTimerIntervalInSec;
    memoryThrottleLimits.AllocationTimeoutInMs = KtlLogManager::MemoryThrottleLimits::_DefaultAllocationTimeoutInMs;
    memoryThrottleLimits.MaximumDestagingWriteOutstanding = KtlLogManager::MemoryThrottleLimits::_DefaultMaximumDestagingWriteOutstanding;
    memoryThrottleLimits.SharedLogThrottleLimit = KtlLogManager::MemoryThrottleLimits::_DefaultSharedLogThrottleLimit;

    accelerateFlushLimits.AccelerateFlushActiveTimerInMs = KtlLogManager::AcceleratedFlushLimits::DefaultAccelerateFlushActiveTimerInMs;
    accelerateFlushLimits.AccelerateFlushPassiveTimerInMs = KtlLogManager::AcceleratedFlushLimits::DefaultAccelerateFlushPassiveTimerInMs;
    accelerateFlushLimits.AccelerateFlushActivePercent = KtlLogManager::AcceleratedFlushLimits::DefaultAccelerateFlushActivePercent;
    accelerateFlushLimits.AccelerateFlushPassivePercent = KtlLogManager::AcceleratedFlushLimits::DefaultAccelerateFlushPassivePercent;
    
    OverlayManager::SPtr overlayManager;

    status = OverlayManager::Create(overlayManager,
                                    memoryThrottleLimits,
                                    accelerateFlushLimits,
                                    Allocator,
                                    AllocationTag
                                    );

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)&Allocator.GetKtlSystem(), (std::uint64_t)0);
        return(status);
    }

    {
        std::lock_guard guard(gs_CreateStopOverlayManagerLock);
        //
        // Register the overlay manager. RegisterGlobalObject is atomic as
        // it adds the object under a lock. So it is safe to use that as a
        // way to determine which thread should start the service.
        //
        status = Allocator.GetKtlSystem().RegisterGlobalObject(overlayManagerName,
                                                               *overlayManager);
        if (status == ktl::status::object_name_collision)
        {
            LookupOverlayManager(Allocator, overlayManager);
            if (!overlayManager)
            {
                KTraceFailedAsyncRequest(ktl::status::object_type_mismatch, nullptr, (std::uint64_t)&Allocator.GetKtlSystem(), 0);
                return ktl::status::object_type_mismatch;
            }
            if (overlayManager->_RegistrationStatus == ktl::status::pending)
            {
                // Reserve the wait before counting this caller. No allocation
                // can then fail between taking a usage and waiting for open.
                auto waitStatus = overlayManager->_OpenWaitEvent.CreateWaitContext(AllocationTag, Allocator, Wait);
                if (!ktl::status::succeeded(waitStatus)) { return waitStatus; }
            }
        }
        else if (!ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)&Allocator.GetKtlSystem(), 0);
            return status;
        }
    
        overlayManager->IncrementUsageCount();
    }
    
    OM = std::move(overlayManager);

    return(status);
}

ktl::StatusCode FileObjectTable::StopAndUnregisterOverlayManager(
    /* [in] */ KAllocator& Allocator,
    /* [in][optional] */ OverlayManager* OM
)
{
    //
    // Create and register the overlay manager
    //
    ktl::StatusCode status = ktl::status::success;
    std::int32_t count = 0;
    OverlayManager::SPtr overlayManager;

    if (OM == nullptr)
    {
        LookupOverlayManager(Allocator, overlayManager);
    } else {
        overlayManager = OM;
    }

    if (overlayManager)
    {
        {
            std::lock_guard guard(gs_CreateStopOverlayManagerLock);
            count = overlayManager->DecrementUsageCount();

            //
            // Only last caller should do the actual cleanup
            //
            if (count == 0)
            {
                //
                // Unregister the overlay manager
                //
                Allocator.GetKtlSystem().UnregisterGlobalObject(overlayManagerName);
            } else {
                return(ktl::status::success);
            }
        }
        //
        // KAsyncService will not allow the service to be stopped
        // multiple times and so it is safe for multiple threads to
        // race and stop the service.
        //      
        KServiceSynchronizer        serviceSync;
        status = overlayManager->StartServiceClose(nullptr,       // ParentAsync
                                                  serviceSync.CloseCompletionCallback());
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)overlayManager.RawPtr(), (std::uint64_t)0);
            return status;
        }

        status = serviceSync.WaitForCompletion();
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)overlayManager.RawPtr(), (std::uint64_t)0);
        }
    } else {
        status = ktl::status::not_found;
        KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)&Allocator.GetKtlSystem(), (std::uint64_t)0);
    }
    
    return(status);
}

ktl::Awaitable<ktl::StatusCode> FileObjectTable::StopAndUnregisterOverlayManagerAsync(
    /* [in] */ KAllocator& Allocator,
    /* [in][optional] */ OverlayManager* OM
)
{
    //
    // Create and register the overlay manager
    //
    ktl::StatusCode status = ktl::status::success;
    OverlayManager::SPtr overlayManager;

    if (OM == nullptr)
    {
        LookupOverlayManager(Allocator, overlayManager);
    } else {
        overlayManager = OM;
    }

    if (overlayManager)
    {
        std::int32_t count = 0;
        
        {
            std::lock_guard guard(gs_CreateStopOverlayManagerLock);
            count = overlayManager->DecrementUsageCount();
            
            //
            // Only last caller should do the actual cleanup
            //
            if (count == 0)
            {
                //
                // Unregister the overlay manager
                //
                Allocator.GetKtlSystem().UnregisterGlobalObject(overlayManagerName);
            } else {
                co_return ktl::status::success;
            }
        }
        //
        // KAsyncService will not allow the service to be stopped
        // multiple times and so it is safe for multiple threads to
        // race and stop the service.
        //
        ktl::kservice::CloseAwaiter::SPtr awaiter;
        status = ktl::kservice::CloseAwaiter::Create(
            Allocator,
            KTL_TAG_TEST,
            *overlayManager, 
            awaiter,
            nullptr,
            nullptr);

        if (!ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, nullptr, 0, 0);
            co_return status;
        }

        status =  co_await *awaiter;

        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)overlayManager.RawPtr(), (std::uint64_t)0);
        }
            
    } else {
        status = ktl::status::not_found;
        KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)&Allocator.GetKtlSystem(), (std::uint64_t)0);
    }
    
    co_return status;
}

void FileObjectTable::LookupOverlayManager(
    /* [in] */ KAllocator& Allocator,
    /* [out] */ OverlayManager::SPtr& GlobalOverlayManager
    )
{
    auto overlayManager = Allocator.GetKtlSystem().GetGlobalObjectSharedBase(overlayManagerName);
    GlobalOverlayManager = dynamic_cast<OverlayManager*>(overlayManager.RawPtr());
}
