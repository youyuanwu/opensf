// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module opensf.ktl.logger.shim;
import std;
import opensf.ktl.trace;

std::mutex      FileObjectTable::gs_CreateStopOverlayManagerLock;
   
ktl::StatusCode FileObjectTable::CreateAndRegisterOverlayManager(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
)
{
    ktl::StatusCode status;
    OverlayManager::SPtr overlayManager;
    
    KDbgCheckpointWData(0, "CreateAndRegisterOverlayManager", ktl::status::success,
                        (std::uint64_t)0, (std::uint64_t)&Allocator.GetKtlSystem(), (std::uint64_t)0, 0);
    
    status = CreateAndRegisterOverlayManagerInternal(Allocator, AllocationTag, overlayManager);
    if (status == ktl::status::object_name_collision)
    {
        //
        // Already registered
        //
        return(ktl::status::success);
    }
    
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)&Allocator.GetKtlSystem(), (std::uint64_t)0);
        return(status);
    }

    //
    // Try to start the overlay manager
    //
    KServiceSynchronizer        serviceSync;
    status = overlayManager->StartServiceOpen(nullptr,       // ParentAsync
                                              serviceSync.OpenCompletionCallback(),
                                              nullptr);      // GlobalContextOverride
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)overlayManager.RawPtr(), (std::uint64_t)0);
        return(status);
    }

    ktl::Invariant(! overlayManager->GetThisKtlSystem().DefaultThreadPool().IsCurrentThreadOwned(),
        "! overlayManager->GetThisKtlSystem().DefaultThreadPool().IsCurrentThreadOwned()");
    status = serviceSync.WaitForCompletion();
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)overlayManager.RawPtr(), (std::uint64_t)0);
        return(status);
    }

    KDbgCheckpointWData(0, "CreateAndRegisterOverlayManager created", ktl::status::success,
                        (std::uint64_t)overlayManager.RawPtr(), (std::uint64_t)&Allocator.GetKtlSystem(), (std::uint64_t)0, 0);
    
    return(ktl::status::success);
}

ktl::Awaitable<ktl::StatusCode> FileObjectTable::CreateAndRegisterOverlayManagerAsync(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [out] */ OverlayManager::SPtr& Result
)
{
    ktl::StatusCode status;
    OverlayManager::SPtr overlayManager;

    status = CreateAndRegisterOverlayManagerInternal(Allocator, AllocationTag, overlayManager);
    if (status == ktl::status::object_name_collision)
    {
        //
        // Wait for the overlay manager to be fully opened
        //
        KAsyncEvent::WaitContext::SPtr waitContext;

        status = overlayManager->CreateOpenWaitContext(waitContext);
        if (! ktl::status::succeeded(status))
        {
            co_return status;
        }

        status = co_await waitContext->StartWaitUntilSetAsync(nullptr);
        if (ktl::status::succeeded(status)) { Result = std::move(overlayManager); }
        co_return status;
    }
    
    if (! ktl::status::succeeded(status))
    {
        co_return status;
    }

    ktl::kservice::OpenAwaiter::SPtr awaiter;
    status = ktl::kservice::OpenAwaiter::Create(
        Allocator,
        AllocationTag,
        *overlayManager, 
        awaiter,
        nullptr);

    if (!ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)overlayManager.RawPtr(), (std::uint64_t)0);
        co_return status;
    }

    status = co_await *awaiter;
    if (ktl::status::succeeded(status)) { Result = std::move(overlayManager); }
    co_return status;
}

static constexpr wchar_t overlayManagerName[] = L"OVERLAY_MANAGER";

ktl::StatusCode FileObjectTable::CreateAndRegisterOverlayManagerInternal(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [out] */ OverlayManager::SPtr &OM
)
{
    ktl::StatusCode status = ktl::status::success;
    //
    // Create and register the overlay manager
    //
    KtlLogManager::MemoryThrottleLimits memoryThrottleLimits;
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
        }
        else if (!ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)&Allocator.GetKtlSystem(), 0);
            return status;
        }
    
        //
        // Only the first should return STATUS_SUCCESS as that will start
        // the OverlayManager service
        //
        std::int32_t count = overlayManager->IncrementUsageCount();
        status = (count == 1) ? ktl::status::success : ktl::status::object_name_collision;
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
