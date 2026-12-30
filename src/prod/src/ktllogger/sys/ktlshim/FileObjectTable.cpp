// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#ifdef UNIFY
#define UPASSTHROUGH 1
#endif

#pragma prefast(push)
#pragma prefast(disable: 28167, "DevDiv:422165: Prefast not recognizing c++ dtor being called")

#include "KtlLogShimKernel.h"

import std;

#if defined(UDRIVER) || defined(KDRIVER)
FileObjectEntry::FileObjectEntry()
{
}

FileObjectEntry::~FileObjectEntry()
{
}

ktl::StatusCode FileObjectEntry::Create(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [out] */ FileObjectEntry::SPtr& FOE)
{
    ktl::StatusCode status;

    FOE = nullptr;
    
    FileObjectEntry::SPtr fileObjectEntry = _new(AllocationTag, Allocator) FileObjectEntry();

    if (! fileObjectEntry)
    {
        KTraceOutOfMemory( 0, STATUS_INSUFFICIENT_RESOURCES, 0, 0, 0);
        status = STATUS_INSUFFICIENT_RESOURCES;
        return(status);
    }

    status = fileObjectEntry->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    FOE = std::move(fileObjectEntry);
    return(STATUS_SUCCESS);
}


FileObjectTable::FileObjectTable(
    ) :
   _Table(FileObjectEntry::GetLinksOffset(),
          KNodeTable<FileObjectEntry>::CompareFunction(&FileObjectEntry::Comparator)),
   _RequestList(FIELD_OFFSET(RequestMarshallerKernel, _ListEntry)),
   _IoBufferElementList(FIELD_OFFSET(KIoBufferElementKernel, _ListEntry))
{
    _LookupKey = _new(GetThisAllocationTag(), GetThisAllocator()) FileObjectEntry();
    if (! _LookupKey)
    {
        KTraceOutOfMemory( 0, STATUS_INSUFFICIENT_RESOURCES, 0, 0, 0);
        SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES);
        return;
    }

    if (! ktl::status::succeeded(_LookupKey->Status()))
    {
        SetConstructorStatus(_LookupKey->Status());     
    }        
}

FileObjectTable::~FileObjectTable()
{
    ClearObjects();
}


ktl::StatusCode
FileObjectTable::Create(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [out] */ FileObjectTable::SPtr& FOT
    )
{
    ktl::StatusCode status = STATUS_SUCCESS;
    FileObjectTable::SPtr fot;

    FOT = nullptr;
    
    fot = _new(AllocationTag, Allocator) FileObjectTable();
    if (fot == nullptr)
    {
        KTraceOutOfMemory( 0, STATUS_INSUFFICIENT_RESOURCES, 0, 0, 0);
        return(STATUS_INSUFFICIENT_RESOURCES);
    }

    if (! ktl::status::succeeded(fot->Status()))
    {
        return(fot->Status());
    }

    OverlayManager::SPtr overlayManager;

    LookupOverlayManager(Allocator, overlayManager);
    
    if (overlayManager)
    {
        fot->_OverlayManager = overlayManager;
    } else {
#if DBG
        KInvariant(false);   // Don't bring machine down unless debugging
#endif
        status = STATUS_INTERNAL_ERROR;
        KTraceFailedAsyncRequest(status, NULL, 0, 0);
    }       
    
    fot->_ObjectIdIndex = 1;
    
    FOT = std::move(fot);
    
    return(status);
}

void
FileObjectTable::ClearObjects(
    )
{
    FileObjectEntry* entry = NULL;
    
    //
    // Walk the table and remove each entry as we need to remove the
    // reference to each of them so they are freed. Entries cannot be
    // cleared while holding the spinlock as the destructor may invoke
    // a Zw api that should be called at passive level
    //
    do
    {
        K_LOCK_BLOCK(_Lock)
        {
            entry = _Table.First();
            if (entry != NULL)
            {
                _Table.Remove(*entry);
            }
        }

        if (entry != NULL)
        {
            KDbgCheckpointWData(0, "Clear Object", STATUS_SUCCESS,
                                (std::uint64_t)this,
                                (std::uint64_t)entry->_ObjectHolder.GetObjectId(),
                                (std::uint64_t)0,
                                (std::uint64_t)0);
            
            entry->_ObjectHolder.ClearObject();
            entry->Release();
        }
    } while (entry != NULL);

}

void
FileObjectTable::AddObject(
    /* [in] */ KSharedBase& ObjectPtr,
    /* [in][optional] */ KSharedBase* const CloseContext,
    /* [in] */ FileObjectEntry& FileObjectEntry,
    /* [in] */ RequestMarshaller::OBJECT_TYPE ObjectType,
    /* [in] */ std::uint64_t ObjectId
    )
{
    KSharedBase::SPtr objectPtr = &ObjectPtr;
    KSharedBase::SPtr closeContext = CloseContext;
    FileObjectEntry::SPtr fileObjectEntry = &FileObjectEntry;

    //
    // Object id is the address of the object itself. Entry will take a
    // refcount on the object which gets released when the entry is
    // removed or the table is cleared
    //
    fileObjectEntry->_ObjectHolder.SetObject(ObjectType,
                                             ObjectId,
                                             objectPtr.RawPtr(),
                                             closeContext);

    K_LOCK_BLOCK(_Lock)
    {
        if (_Table.Insert(*fileObjectEntry))
        {
            //
            // Entry added, take a refcount on the entry to keep it
            // alive while it is in the table. Ref is released when
            // removed from the table or when the table is destructed
            //
            fileObjectEntry->AddRef();

            KDbgCheckpointWData(0, "Add Object", STATUS_SUCCESS,
                                (std::uint64_t)this,
                                (std::uint64_t)ObjectId,
                                (std::uint64_t)0,
                                (std::uint64_t)0);
            
            if (ObjectType == RequestMarshaller::LogManager)
            {
                KInvariant(_LogManager == nullptr);
                
                _LogManager = up_cast<KtlLogManagerKernel>(objectPtr);

            }
        } else {
            //
            // Entry already exists - this shouldn't happen
            //
            KInvariant(false);
        }
    }
}


ktl::StatusCode
FileObjectTable::RemoveObject(
    /* [in] */ std::uint64_t ObjectId
    )
{
    FileObjectEntry* fileObjectEntry;
    
    K_LOCK_BLOCK(_Lock)
    {
        _LookupKey->_ObjectHolder.SetObjectId(ObjectId);
        
        fileObjectEntry = _Table.Lookup(*_LookupKey);
        
        if (fileObjectEntry == NULL)
        {
            return(STATUS_NOT_FOUND);
        }

        _Table.Remove(*fileObjectEntry);

        KDbgCheckpointWData(0, "Remove Object", STATUS_SUCCESS,
                            (std::uint64_t)this,
                            (std::uint64_t)ObjectId,
                            (std::uint64_t)0,
                            (std::uint64_t)0);
        
        if (fileObjectEntry->_ObjectHolder.GetObjectType() == RequestMarshaller::LogManager)
        {
            if (_LogManager->Status() != STATUS_PENDING)
            {
                KTraceFailedAsyncRequest(_LogManager->Status(), NULL, 0, 0);
            }
        }
        fileObjectEntry->_ObjectHolder.ClearObject();

        //
        // Release the reference taken when the entry was added to the
        // table.
        //
        fileObjectEntry->Release();
    }
    
    return(STATUS_SUCCESS);
}

ktl::StatusCode
FileObjectTable::LookupObject(
    /* [in] */ std::uint64_t ObjectId,
    /* [out] */ KtlLogObjectHolder& ObjectHolder
    )
{
    FileObjectEntry* fileObjectEntry;
    
    K_LOCK_BLOCK(_Lock)
    {
        _LookupKey->_ObjectHolder.SetObjectId(ObjectId);
        
        fileObjectEntry = _Table.Lookup(*_LookupKey);
        
        if (fileObjectEntry == NULL)
        {

            KDbgCheckpointWData(0, "Object not found", STATUS_NOT_FOUND,
                                (std::uint64_t)this,
                                (std::uint64_t)ObjectId,
                                (std::uint64_t)0,
                                (std::uint64_t)0);

            return(STATUS_NOT_FOUND);
        }

        //
        // Take an extra refcount and pass it back to the caller.
        // Caller is reponsible to free it. Do not send back the close
        // context
        //
        ObjectHolder = fileObjectEntry->_ObjectHolder;
        ObjectHolder.ResetCloseContext();
    }
    return(STATUS_SUCCESS);
}

void*
FileObjectTable::LookupObjectPointer(
    /* [in] */ std::uint64_t ObjectId
    )
{
    FileObjectEntry* fileObjectEntry = NULL;
    
    K_LOCK_BLOCK(_Lock)
    {
        _LookupKey->_ObjectHolder.SetObjectId(ObjectId);
        
        fileObjectEntry = _Table.Lookup(*_LookupKey);
        
        if (fileObjectEntry == NULL)
        {

            KDbgCheckpointWData(0, "Object not found", STATUS_NOT_FOUND,
                                (std::uint64_t)this,
                                (std::uint64_t)ObjectId,
                                (std::uint64_t)0,
                                (std::uint64_t)0);

            return(NULL);
        }
    }
    
    return(fileObjectEntry->_ObjectHolder.GetObjectPointer());
}

ktl::StatusCode
FileObjectTable::AddRequest(
    /* [in] */ RequestMarshallerKernel* Request
)
{
    ktl::StatusCode status = STATUS_SUCCESS;

    K_LOCK_BLOCK(_RequestLock)
    {
        status = _RequestList.Add(Request);
    }
    
    return(status);
}

void
FileObjectTable::RemoveRequest(
    /* [in] */ RequestMarshallerKernel* Request
)
{
    K_LOCK_BLOCK(_RequestLock)
    {
        _RequestList.Remove(Request);
    }
}

void
FileObjectTable::CancelAllRequests(
)
{
    //
    // Ensure this is not invoked by a KTL thread
    //
    KInvariant(!GetThisKtlSystem().DefaultThreadPool().IsCurrentThreadOwned());
    
    RequestMarshallerKernel::SPtr request = nullptr;

    KDbgPrintfInformational("StartCancelAllRequests %p\n", this);
    
    _RequestList.SignalWhenEmpty();

    K_LOCK_BLOCK(_RequestLock)
    {
        request = _RequestList.PeekHead();
        while (request)
        {   
            request->_ObjectCancelCallback();

            request = _RequestList.Next(request.RawPtr());
        }
    }

    if (_RequestList.IsListEmpty())
    {
        _RequestList.WaitForEmpty();
    }
    KDbgPrintfInformational("EndCancelAllRequests %p\n", this);
}

void
FileObjectTable::FindRequest(
    /* [in] */ std::uint64_t RequestId,
    /* [out] */ RequestMarshallerKernel::SPtr& Request
    )
{
    K_LOCK_BLOCK(_RequestLock)
    {
        Request = _RequestList.Find(&RequestId);
    }
}

ktl::StatusCode
FileObjectTable::AddIoBufferElement(
    /* [in] */ KIoBufferElementKernel& Element
)
{
    ktl::StatusCode status = STATUS_SUCCESS;

    K_LOCK_BLOCK(_IoBufferElementLock)
    {
        status = _IoBufferElementList.Add(&Element);
    }

    _IoBufferElementsSize += Element.QuerySize();
    
    return(status);
}

void
FileObjectTable::RemoveIoBufferElement(
    /* [in] */ KIoBufferElementKernel& Element
)
{
    _IoBufferElementsSize -= Element.QuerySize();
    
    K_LOCK_BLOCK(_IoBufferElementLock)
    {
        _IoBufferElementList.Remove(&Element);
    }
    
}

void
FileObjectTable::WaitForAllIoBufferElements(
)
{
    //
    // Ensure this is not invoked by a KTL thread
    //
    KInvariant(!GetThisKtlSystem().DefaultThreadPool().IsCurrentThreadOwned());
    
    KDbgPrintfInformational("StartWaitForAllIoElements %p\n", this);
    
    _IoBufferElementList.SignalWhenEmpty(); 
    _IoBufferElementList.WaitForEmpty();
    
    KDbgPrintfInformational("EndWaitForAllIoElements %p\n", this);
}
#endif

std::mutex      FileObjectTable::gs_CreateStopOverlayManagerLock;
   
ktl::StatusCode FileObjectTable::CreateAndRegisterOverlayManager(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
)
{
    ktl::StatusCode status;
    OverlayManager::SPtr overlayManager;
    
    KDbgCheckpointWData(0, "CreateAndRegisterOverlayManager", STATUS_SUCCESS,
                        (std::uint64_t)0, (std::uint64_t)&Allocator.GetKtlSystem(), (std::uint64_t)0, 0);
    
    status = CreateAndRegisterOverlayManagerInternal(Allocator, AllocationTag, overlayManager);
    if (status == STATUS_OBJECT_NAME_COLLISION)
    {
        //
        // Already registered
        //
        return(STATUS_SUCCESS);
    }
    
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, NULL, (std::uint64_t)&Allocator.GetKtlSystem(), (std::uint64_t)0);
        return(status);
    }

    //
    // Try to start the overlay manager
    //
    KServiceSynchronizer        serviceSync;
    status = overlayManager->StartServiceOpen(NULL,       // ParentAsync
                                              serviceSync.OpenCompletionCallback(),
                                              NULL);      // GlobalContextOverride
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, NULL, (std::uint64_t)overlayManager.RawPtr(), (std::uint64_t)0);
        return(status);
    }

    KInvariant(! overlayManager->GetThisKtlSystem().DefaultThreadPool().IsCurrentThreadOwned());
    status = serviceSync.WaitForCompletion();
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, NULL, (std::uint64_t)overlayManager.RawPtr(), (std::uint64_t)0);
        return(status);
    }

    KDbgCheckpointWData(0, "CreateAndRegisterOverlayManager created", STATUS_SUCCESS,
                        (std::uint64_t)overlayManager.RawPtr(), (std::uint64_t)&Allocator.GetKtlSystem(), (std::uint64_t)0, 0);
    
    return(STATUS_SUCCESS);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode> FileObjectTable::CreateAndRegisterOverlayManagerAsync(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
)
{
    ktl::StatusCode status;
    OverlayManager::SPtr overlayManager;

    status = CreateAndRegisterOverlayManagerInternal(Allocator, AllocationTag, overlayManager);
    if (status == STATUS_OBJECT_NAME_COLLISION)
    {
#if defined(UPASSTHROUGH)       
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
#else
        status = STATUS_SUCCESS;
#endif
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
        KTraceFailedAsyncRequest(status, NULL, (std::uint64_t)overlayManager.RawPtr(), (std::uint64_t)0);
        co_return status;
    }

    status = co_await *awaiter;

    co_return status;    
}
#endif

#define OVERLAY_MANAGER L"OVERLAY_MANAGER"

ktl::StatusCode FileObjectTable::CreateAndRegisterOverlayManagerInternal(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [out] */ OverlayManager::SPtr &OM
)
{
    ktl::StatusCode status = STATUS_SUCCESS;
    //
    // Create and register the overlay manager
    //
    KtlLogManager::MemoryThrottleLimits memoryThrottleLimits;
    KtlLogManager::SharedLogContainerSettings sharedLogContainerSettings;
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

    //
    // Use global default settings in the case that FabricNode does not
    // call down to configure the initial shared log container default
    // settings. This should only be the case where unit tests are
    // being run.
    //
    KGuid guidNull(0x00000000,0x0000,0x0000,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00);
    sharedLogContainerSettings.Path[0] = 0;
    sharedLogContainerSettings.LogContainerId = guidNull;
    sharedLogContainerSettings.LogSize = KtlLogManager::SharedLogContainerSettings::_DefaultLogSize;
    sharedLogContainerSettings.MaximumNumberStreams = KtlLogManager::SharedLogContainerSettings::_DefaultMaximumNumberStreamsMax;
    sharedLogContainerSettings.MaximumRecordSize = 0;
    sharedLogContainerSettings.Flags = 0;

    accelerateFlushLimits.AccelerateFlushActiveTimerInMs = KtlLogManager::AcceleratedFlushLimits::DefaultAccelerateFlushActiveTimerInMs;
    accelerateFlushLimits.AccelerateFlushPassiveTimerInMs = KtlLogManager::AcceleratedFlushLimits::DefaultAccelerateFlushPassiveTimerInMs;
    accelerateFlushLimits.AccelerateFlushActivePercent = KtlLogManager::AcceleratedFlushLimits::DefaultAccelerateFlushActivePercent;
    accelerateFlushLimits.AccelerateFlushPassivePercent = KtlLogManager::AcceleratedFlushLimits::DefaultAccelerateFlushPassivePercent;
    
    OverlayManager::SPtr overlayManager;

    status = OverlayManager::Create(overlayManager,
                                    memoryThrottleLimits,
                                    sharedLogContainerSettings,
                                    accelerateFlushLimits,
                                    Allocator,
                                    AllocationTag
                                    );

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, NULL, (std::uint64_t)&Allocator.GetKtlSystem(), (std::uint64_t)0);
        return(status);
    }

#if defined(UPASSTHROUGH)
    K_LOCK_BLOCK(gs_CreateStopOverlayManagerLock)
    {
        //
        // Register the overlay manager. RegisterGlobalObject is atomic as
        // it adds the object under a lock. So it is safe to use that as a
        // way to determine which thread should start the service.
        //
        status = Allocator.GetKtlSystem().RegisterGlobalObject(OVERLAY_MANAGER,
                                                               *overlayManager);
        if (! ktl::status::succeeded(status))
        {
            overlayManager = nullptr;
            LookupOverlayManager(Allocator, overlayManager);
            KInvariant(overlayManager);
        }
    
        //
        // Only the first should return STATUS_SUCCESS as that will start
        // the OverlayManager service
        //
        std::int32_t count = overlayManager->IncrementUsageCount();
        status = (count == 1) ? STATUS_SUCCESS : STATUS_OBJECT_NAME_COLLISION;
    }
#else
    //
    // Register the overlay manager. RegisterGlobalObject is atomic as
    // it adds the object under a lock. So it is safe to use that as a
    // way to determine which thread should start the service.
    //
    status = Allocator.GetKtlSystem().RegisterGlobalObject(OVERLAY_MANAGER,
                                                           *overlayManager);
    if (! ktl::status::succeeded(status))
    {
        overlayManager = nullptr;
        KTraceFailedAsyncRequest(status, NULL, (std::uint64_t)overlayManager.RawPtr(), (std::uint64_t)0);
        return(status);
    }
#endif
    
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
    ktl::StatusCode status = STATUS_SUCCESS;
#if defined(UPASSTHROUGH)
    std::int32_t count = 0;
#endif
    OverlayManager::SPtr overlayManager;

    if (OM == NULL)
    {
        LookupOverlayManager(Allocator, overlayManager);
    } else {
        overlayManager = OM;
    }

    if (overlayManager)
    {
#if defined(UPASSTHROUGH)
        K_LOCK_BLOCK(gs_CreateStopOverlayManagerLock)
        {
            count = overlayManager->DecrementUsageCount();

            //
            // Only last caller should do the actual cleanup
            //
            if (count == 0)
            {
                //
                // Unregister the overlay manager
                //
                Allocator.GetKtlSystem().UnregisterGlobalObject(OVERLAY_MANAGER);
            } else {
                return(STATUS_SUCCESS);
            }
        }
#else
        //
        // Unregister the overlay manager
        //
        Allocator.GetKtlSystem().UnregisterGlobalObject(OVERLAY_MANAGER);
#endif
        //
        // KAsyncService will not allow the service to be stopped
        // multiple times and so it is safe for multiple threads to
        // race and stop the service.
        //      
        KServiceSynchronizer        serviceSync;
        status = overlayManager->StartServiceClose(NULL,       // ParentAsync
                                                  serviceSync.CloseCompletionCallback());
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, NULL, (std::uint64_t)overlayManager.RawPtr(), (std::uint64_t)0);
        }

        status = serviceSync.WaitForCompletion();
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, NULL, (std::uint64_t)overlayManager.RawPtr(), (std::uint64_t)0);
        }
    } else {
        status = STATUS_NOT_FOUND;
        KTraceFailedAsyncRequest(status, NULL, (std::uint64_t)&Allocator.GetKtlSystem(), (std::uint64_t)0);
    }
    
    return(status);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode> FileObjectTable::StopAndUnregisterOverlayManagerAsync(
    /* [in] */ KAllocator& Allocator,
    /* [in][optional] */ OverlayManager* OM
)
{
    //
    // Create and register the overlay manager
    //
    ktl::StatusCode status = STATUS_SUCCESS;
    OverlayManager::SPtr overlayManager;

    if (OM == NULL)
    {
        LookupOverlayManager(Allocator, overlayManager);
    } else {
        overlayManager = OM;
    }

    if (overlayManager)
    {
#if defined(UPASSTHROUGH)
        std::int32_t count = 0;
        
        K_LOCK_BLOCK(gs_CreateStopOverlayManagerLock)
        {
            count = overlayManager->DecrementUsageCount();
            
            //
            // Only last caller should do the actual cleanup
            //
            if (count == 0)
            {
                //
                // Unregister the overlay manager
                //
                Allocator.GetKtlSystem().UnregisterGlobalObject(OVERLAY_MANAGER);
            } else {
                co_return STATUS_SUCCESS;
            }
        }
#else
        //
        // Unregister the overlay manager
        //
        Allocator.GetKtlSystem().UnregisterGlobalObject(OVERLAY_MANAGER);
#endif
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
            KTraceFailedAsyncRequest(status, NULL, 0, 0);
            co_return status;
        }

        status =  co_await *awaiter;

        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, NULL, (std::uint64_t)overlayManager.RawPtr(), (std::uint64_t)0);
        }
            
    } else {
        status = STATUS_NOT_FOUND;
        KTraceFailedAsyncRequest(status, NULL, (std::uint64_t)&Allocator.GetKtlSystem(), (std::uint64_t)0);
    }
    
    co_return status;
}
#endif

void FileObjectTable::LookupOverlayManager(
    /* [in] */ KAllocator& Allocator,
    /* [out] */ OverlayManager::SPtr& GlobalOverlayManager
    )
{
    KSharedBase::SPtr overlayManager;   
    opensf::utf16::code_unit overlayManagerText[sizeof(OVERLAY_MANAGER) / sizeof(opensf::utf16::code_unit)];

    KMemCpySafe(overlayManagerText, sizeof(overlayManagerText), OVERLAY_MANAGER, sizeof(OVERLAY_MANAGER));
    
    overlayManager = Allocator.GetKtlSystem().GetGlobalObjectSharedBase(overlayManagerText);
    GlobalOverlayManager = down_cast<OverlayManager>(overlayManager);
}



#pragma prefast(pop)
