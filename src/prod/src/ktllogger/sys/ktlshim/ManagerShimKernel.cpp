// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#ifdef UNIFY
#define UPASSTHROUGH 1
#endif

#include "KtlLogShimKernel.h"

import std;

//************************************************************************************
//
// KtlLogManager Implementation
//
//************************************************************************************

KtlLogManagerKernel::~KtlLogManagerKernel()
{
}


//
// KDRIVER, UDRIVER and DAEMON expect that the overlay manager is
// created outside of the KtlLogManagerKernel
//
#if defined(KDRIVER) || defined(UDRIVER) || defined(DAEMON)
KtlLogManagerKernel::KtlLogManagerKernel(
    /* [in] */ OverlayManager& GlobalOverlayManager
    )
{
    _OverlayManager = &GlobalOverlayManager;

#if defined(UDRIVER) || defined(KDRIVER)
    _ObjectId = 0;
    _FileObjectTable = NULL;
#endif
}

#ifdef KDRIVER
ktl::StatusCode
KtlLogManager::CreateDriver(
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ KAllocator& Allocator,
    /* [out] */ KtlLogManager::SPtr& Result
    )
{
    static_cast<void>(AllocationTag);
    static_cast<void>(Allocator);
    
    ktl::StatusCode status;
    
    KInvariant(false);
    Result = nullptr;
    status = STATUS_NOT_SUPPORTED;

    return(status);
}

ktl::StatusCode
KtlLogManager::CreateInproc(
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ KAllocator& Allocator,
    /* [out] */ KtlLogManager::SPtr& Result
    )
{
    static_cast<void>(AllocationTag);
    static_cast<void>(Allocator);
    
    ktl::StatusCode status;
    
    KInvariant(false);
    Result = nullptr;
    status = STATUS_NOT_SUPPORTED;

    return(status);
}
#endif

#ifdef UDRIVER
ktl::StatusCode
KtlLogManager::CreateInproc(
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ KAllocator& Allocator,
    /* [out] */ KtlLogManager::SPtr& Result
)
{
    static_cast<void>(AllocationTag);
    static_cast<void>(Allocator);

    ktl::StatusCode status;

    KInvariant(false);
    Result = nullptr;
    status = STATUS_NOT_SUPPORTED;

    return(status);
}
#endif

void
KtlLogManagerKernel::OnServiceOpen(
    )
{
    ktl::StatusCode status = STATUS_SUCCESS;
    
    CompleteOpen(status);
}

void
KtlLogManagerKernel::OnServiceClose(
)
{
    CompleteClose(STATUS_SUCCESS);
}
#endif

//
// In the UPASSTHROUGH (inproc) case, there is no separate hosting as
// there is for the UDRIVER, KDRIVER and DAEMON cases so the overlay
// manager needs to be created on demand
//
#ifdef UPASSTHROUGH
KtlLogManagerKernel::KtlLogManagerKernel() = default;

#if defined(PLATFORM_UNIX)
ktl::StatusCode
KtlLogManager::CreateDriver(
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ KAllocator& Allocator,
    /* [out] */ KtlLogManager::SPtr& Result
    )
{
    static_cast<void>(AllocationTag);
    static_cast<void>(Allocator);
    
    ktl::StatusCode status;
    
    KInvariant(false);
    Result = nullptr;
    status = STATUS_NOT_SUPPORTED;

    return(status);
}
#endif

ktl::StatusCode
KtlLogManager::CreateInproc(
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ KAllocator& Allocator,
    /* [out] */ KtlLogManager::SPtr& Result
    )
{
    ktl::StatusCode status;
    KtlLogManagerKernel::SPtr logManKernel;
    OverlayManager::SPtr overlayManager;

    Result = nullptr;
    
    logManKernel = _new(AllocationTag, Allocator) KtlLogManagerKernel();
    if (! logManKernel)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, NULL, AllocationTag, 0);
        return(status);
    }

    status = logManKernel->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    Result = logManKernel.RawPtr();
    return(status);
}

void
KtlLogManagerKernel::OnServiceOpen(
    )
{
    OpenTask();
}

ktl::Task KtlLogManagerKernel::OpenTask()
{
    ktl::StatusCode status;
    
    status = co_await FileObjectTable::CreateAndRegisterOverlayManagerAsync(GetThisAllocator(), GetThisAllocationTag());

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, (std::uint64_t)&GetThisKtlSystem(), 0);
    }

    FileObjectTable::LookupOverlayManager(GetThisAllocator(), _OverlayManager);
    KInvariant(_OverlayManager != nullptr);
    
    CompleteOpen(status);
    co_return;
}

void
KtlLogManagerKernel::OnServiceClose(
    )
{
    CloseTask();
}

ktl::Task KtlLogManagerKernel::CloseTask()
{
    ktl::StatusCode status;
    
    status = co_await FileObjectTable::StopAndUnregisterOverlayManagerAsync(GetThisAllocator(), _OverlayManager.RawPtr());

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, (std::uint64_t)&GetThisKtlSystem(), (std::uint64_t)_OverlayManager.RawPtr());
    }
    
    _OverlayManager = nullptr;
    CompleteClose(status);
    co_return;
}

#endif


void
KtlLogManagerKernel::OnServiceReuse(
    )
{
    KInvariant(false);
}


ktl::StatusCode
KtlLogManagerKernel::StartOpenLogManager(  
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ OpenCompletionCallback OpenCallbackPtr,
    /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride
    )
{
    ktl::StatusCode status;

    //
    // Start the KtlLogManager service, continue at KtlLogManagerKernel::OnServiceOpen
    //
    status = StartOpen(ParentAsync,
                       OpenCallbackPtr,
                       GlobalContextOverride);
    
    return(status);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogManagerKernel::OpenLogManagerAsync(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride
    )
{
    ktl::kservice::OpenAwaiter::SPtr awaiter;
    ktl::StatusCode status = ktl::kservice::OpenAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *this,
        awaiter,
        ParentAsync,
        GlobalContextOverride);

    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    status = co_await *awaiter;
    co_return status;
}
#endif


ktl::StatusCode
KtlLogManagerKernel::StartCloseLogManager(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
    )
{
    ktl::StatusCode status;

    //
    // Close the KtlLogManager service, continue at OnCloseService
    //
    status = StartClose(ParentAsync,
                        CloseCallbackPtr);

    return(status);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogManagerKernel::CloseLogManagerAsync(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync
    )
{
    ktl::kservice::CloseAwaiter::SPtr awaiter;
    ktl::StatusCode status = ktl::kservice::CloseAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *this,
        awaiter,
        ParentAsync,
        nullptr);

    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    status = co_await *awaiter;
    co_return status;
}
#endif
                
//
// CreateLogContainer
//
void
KtlLogManagerKernel::AsyncCreateLogContainerKernel::OnCompleted(
    )
{
    _Path = nullptr;
    _LogContainer = nullptr;
}


void
KtlLogManagerKernel::AsyncCreateLogContainerKernel::LogContainerCreated(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();
    
    _LogManager->ReleaseActivities();
    
    if (ktl::status::succeeded(status))
    {
        (*_ResultLogContainerPtr) = std::move(reinterpret_cast<KtlLogContainer::SPtr&>(_LogContainer));
    }
    
    Complete(status);
}

void
KtlLogManagerKernel::AsyncCreateLogContainerKernel::OnStart(
    )
{
    ktl::StatusCode status;

#ifdef UPASSTHROUGH
    //
    // Ensure path name is not too long
    //
    if (_Path != nullptr)
    {
        if (_Path->Length() > KtlLogManager::MaxPathnameLengthInChar-1)
        {
            status = STATUS_INVALID_PARAMETER;
            KTraceFailedAsyncRequest(status, this, _Path->Length(), KtlLogManager::MaxPathnameLengthInChar-1);
            Complete(status);
            return;
        }
    }
#endif
    
    _LogContainer = _new(GetThisAllocationTag(), GetThisAllocator()) KtlLogContainerKernel(_LogContainerId, _DiskId);

    if (! _LogContainer)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _LogContainer->Status();
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //
    // Perform any mapping of log containers paths
    //
    status = _LogManager->_OverlayManager->MapSharedLogDefaultSettings(_DiskId,
                                                                       _Path,
                                                                       _LogContainerId,
                                                                       _LogSize,
                                                                       _MaximumNumberStreams,
                                                                       _MaximumRecordSize,
                                                                       _Flags);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    //
    // If DiskId not specified then map path to it
    //
    opensf::guid nullGuid = { 0 };
    if ((_Path) && (_DiskId == nullGuid))
    {
        status = _LogManager->_OverlayManager->MapPathToDiskId(*_Path,
                                                               _DiskId);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;
        }
    }           
    
    if (!_LogManager->TryAcquireActivities())
    {
        Complete(K_STATUS_SHUTDOWN_PENDING);
        return;
    }

    KAsyncContextBase::CompletionCallback completion(this, &KtlLogManagerKernel::AsyncCreateLogContainerKernel::LogContainerCreated);
    _BaseAsyncCreateLogContainer->StartCreateLog(_DiskId,
                                                 _Path.RawPtr(),
                                                 _LogContainerId,
                                                 _LogManager->_LogContainerType,
                                                 _LogSize,
                                                 _MaximumNumberStreams,
                                                 _MaximumRecordSize,
                                                 _Flags,
                                                 _LogContainer->_BaseLogContainer,
                                                 this,
                                                 completion);

}

void
KtlLogManagerKernel::AsyncCreateLogContainerKernel::StartCreateLogContainer(
    /* [in] */ KGuid const& DiskId,
    /* [in] */ KtlLogContainerId const& LogContainerId,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaximumNumberStreams,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _DiskId = DiskId;
    _LogContainerId = LogContainerId;
    _LogSize = LogSize;
    _MaximumRecordSize = MaximumRecordSize;
    _Flags = 0;
    _MaximumNumberStreams = MaximumNumberStreams;
    _ResultLogContainerPtr = &LogContainer;

    Start(ParentAsyncContext, CallbackPtr);
}

void
KtlLogManagerKernel::AsyncCreateLogContainerKernel::StartCreateLogContainer(
    /* [in] */ KString const & Path,
    /* [in] */ KtlLogContainerId const& LogContainerId,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaximumNumberStreams,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    opensf::guid nullGUID = { 0 };
    _DiskId = nullGUID;
    _Path = &Path;
    _LogContainerId = LogContainerId;
    _LogSize = LogSize;
    _MaximumRecordSize = MaximumRecordSize;
    _MaximumNumberStreams = MaximumNumberStreams;
    _Flags = 0;
    _ResultLogContainerPtr = &LogContainer;

    Start(ParentAsyncContext, CallbackPtr);
}

void
KtlLogManagerKernel::AsyncCreateLogContainerKernel::StartCreateLogContainer(
    /* [in] */ KGuid const& DiskId,
    /* [in] */ KtlLogContainerId const& LogContainerId,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaximumNumberStreams,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [in] */ std::uint32_t Flags,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _DiskId = DiskId;
    _LogContainerId = LogContainerId;
    _LogSize = LogSize;
    _MaximumRecordSize = MaximumRecordSize;
    _MaximumNumberStreams = MaximumNumberStreams;
    _Flags = Flags;
    _ResultLogContainerPtr = &LogContainer;

    Start(ParentAsyncContext, CallbackPtr);
}

void
KtlLogManagerKernel::AsyncCreateLogContainerKernel::StartCreateLogContainer(
    /* [in] */ KString const & Path,
    /* [in] */ KtlLogContainerId const& LogContainerId,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaximumNumberStreams,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [in] */ std::uint32_t Flags,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    opensf::guid nullGUID = { 0 };
    _DiskId = nullGUID;
    _Path = &Path;
    _LogContainerId = LogContainerId;
    _LogSize = LogSize;
    _MaximumRecordSize = MaximumRecordSize;
    _MaximumNumberStreams = MaximumNumberStreams;
    _Flags = Flags;
    _ResultLogContainerPtr = &LogContainer;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogManagerKernel::AsyncCreateLogContainerKernel::CreateLogContainerAsync(
    /* [in] */ KGuid const& DiskId,
    /* [in] */ KtlLogContainerId const& LogContainerId,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaximumNumberStreams,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    _DiskId = DiskId;
    _Path = nullptr;
    _LogContainerId = LogContainerId;
    _LogSize = LogSize;
    _MaximumRecordSize = MaximumRecordSize;
    _MaximumNumberStreams = MaximumNumberStreams;
    _Flags = 0;
    _ResultLogContainerPtr = &LogContainer;

    status = co_await awaiter;
    co_return status;
}

ktl::Awaitable<ktl::StatusCode>
KtlLogManagerKernel::AsyncCreateLogContainerKernel::CreateLogContainerAsync(
    /* [in] */ KString const & Path,
    /* [in] */ KtlLogContainerId const& LogContainerId,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaximumNumberStreams,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    opensf::guid nullGUID = { 0 };

    _Path = &Path;
    _DiskId = nullGUID;
    _LogContainerId = LogContainerId;
    _LogSize = LogSize;
    _MaximumRecordSize = MaximumRecordSize;
    _MaximumNumberStreams = MaximumNumberStreams;
    _Flags = 0;
    _ResultLogContainerPtr = &LogContainer;

    status = co_await awaiter;
    co_return status;
}

ktl::Awaitable<ktl::StatusCode>
KtlLogManagerKernel::AsyncCreateLogContainerKernel::CreateLogContainerAsync(
    /* [in] */ KGuid const& DiskId,
    /* [in] */ KtlLogContainerId const& LogContainerId,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaximumNumberStreams,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [in] */ std::uint32_t Flags,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    _DiskId = DiskId;
    _Path = nullptr;
    _LogContainerId = LogContainerId;
    _LogSize = LogSize;
    _MaximumRecordSize = MaximumRecordSize;
    _MaximumNumberStreams = MaximumNumberStreams;
    _Flags = Flags;
    _ResultLogContainerPtr = &LogContainer;

    status = co_await awaiter;
    co_return status;
}

ktl::Awaitable<ktl::StatusCode>
KtlLogManagerKernel::AsyncCreateLogContainerKernel::CreateLogContainerAsync(
    /* [in] */ KString const & Path,
    /* [in] */ KtlLogContainerId const& LogContainerId,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaximumNumberStreams,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [in] */ std::uint32_t Flags,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);
    
    opensf::guid nullGUID = { 0 };

    _Path = &Path;
    _DiskId = nullGUID;
    _LogContainerId = LogContainerId;
    _LogSize = LogSize;
    _MaximumRecordSize = MaximumRecordSize;
    _MaximumNumberStreams = MaximumNumberStreams;
    _Flags = Flags;
    _ResultLogContainerPtr = &LogContainer;

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogManagerKernel::AsyncCreateLogContainerKernel::OnReuse(
    )
{
    _BaseAsyncCreateLogContainer->Reuse();
}

void
KtlLogManagerKernel::AsyncCreateLogContainerKernel::OnCancel(
    )
{
    _BaseAsyncCreateLogContainer->Cancel();
    KTraceCancelCalled(this, false, false, 0);
}

KtlLogManagerKernel::AsyncCreateLogContainerKernel::AsyncCreateLogContainerKernel()
{
}

KtlLogManagerKernel::AsyncCreateLogContainerKernel::~AsyncCreateLogContainerKernel()
{
}

ktl::StatusCode
KtlLogManagerKernel::CreateAsyncCreateLogContainerContext(
    /* [out] */ AsyncCreateLogContainer::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogManagerKernel::AsyncCreateLogContainerKernel::SPtr context;

    KInvariant(_OverlayManager != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncCreateLogContainerKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _OverlayManager.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogManager = this;

    OverlayManagerBase::AsyncCreateLog::SPtr createLogContext;
    
    status = _OverlayManager->CreateAsyncCreateLogContext(createLogContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_BaseAsyncCreateLogContainer = down_cast<OverlayManager::AsyncCreateLogOverlay>(createLogContext);

    Context = context.RawPtr();
    
    return(STATUS_SUCCESS);
}

//
// Open log container
//
void
KtlLogManagerKernel::AsyncOpenLogContainerKernel::OpenLogContainerCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    OpenLogContainerFSM(Async.Status());
}

void
KtlLogManagerKernel::AsyncOpenLogContainerKernel::DoComplete(
    /* [in] */ ktl::StatusCode status
    )
{
    _Path = nullptr;
    _LogContainer = nullptr;
    _LogManager->ReleaseActivities();
    Complete(status);
}

void
KtlLogManagerKernel::AsyncOpenLogContainerKernel::OpenLogContainerFSM(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogManagerKernel::AsyncOpenLogContainerKernel::OpenLogContainerCompletion);

    if (! ktl::status::succeeded(Status))
    {
        KInvariant(_State != Initial);
        
        DoComplete(Status);
        return;
    }
    
    switch (_State)
    {
        case Initial:
        {
            opensf::guid nullGuid = { 0 };
            if ((_LogContainerId.Get() == nullGuid) &&
                (_Path))
            {
                _State = LookupLogId;               
                _BaseAsyncQueryLogIdContainer->StartQueryLogId(_Path->AsView(), _LogContainerId, this, completion);
                
                break;
            }

            // Fall through
        }

        case LookupLogId:
        {
            _State = OpenBaseLogContainer;

            _LogContainer = _new(GetThisAllocationTag(), GetThisAllocator()) KtlLogContainerKernel(_LogContainerId, _DiskId);
            if (! _LogContainer)
            {
                Status = STATUS_INSUFFICIENT_RESOURCES;
                KTraceFailedAsyncRequest(Status, this, 0, 0);
                DoComplete(Status);
                return;
            }

            Status = _LogContainer->Status();
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }   

            //
            // Perform any mapping of log containers paths
            //
            std::int64_t logSize;
            std::uint32_t maximumNumberStreams;
            std::uint32_t maximumRecordSize;
            std::uint32_t flags;
            Status = _LogManager->_OverlayManager->MapSharedLogDefaultSettings(_DiskId,
                                                                               _Path,
                                                                               _LogContainerId,
                                                                               logSize,
                                                                               maximumNumberStreams,
                                                                               maximumRecordSize,
                                                                               flags);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            //
            // If DiskId not specified then map path to it
            //
            opensf::guid nullGuid = { 0 };
            if ((_Path) && (_DiskId == nullGuid))
            {
                Status = _LogManager->_OverlayManager->MapPathToDiskId(*_Path,
                                                                       _DiskId);
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    DoComplete(Status);
                    return;
                }
            }           
            
            _BaseAsyncOpenLogContainer->StartOpenLog(_DiskId,
                                                     _Path.RawPtr(),
                                                     _LogContainerId,
                                                     _LogContainer->_BaseLogContainer,
                                                     this,
                                                     completion);           
            break;
        }

        case OpenBaseLogContainer:
        {
            (*_ResultLogContainerPtr) = std::move(reinterpret_cast<KtlLogContainer::SPtr&>(_LogContainer));
            
            DoComplete(STATUS_SUCCESS);   
            return;
        }
        
        default:
        {
            KInvariant(false);
        }
    }    
}

void
KtlLogManagerKernel::AsyncOpenLogContainerKernel::OnStart(
    )
{
    _State = Initial;
    
    if (!_LogManager->TryAcquireActivities())
    {
        Complete(K_STATUS_SHUTDOWN_PENDING);
        return;
    }

#ifdef UPASSTHROUGH
    //
    // Ensure path name is not too long
    //
    if (_Path != nullptr)
    {
        if (_Path->Length() > KtlLogManager::MaxPathnameLengthInChar-1)
        {
            ktl::StatusCode status = STATUS_INVALID_PARAMETER;
            KTraceFailedAsyncRequest(status, this, _Path->Length(), KtlLogManager::MaxPathnameLengthInChar-1);
            DoComplete(status);
            return;
        }
    }
#endif
    
    OpenLogContainerFSM(STATUS_SUCCESS);
}


void
KtlLogManagerKernel::AsyncOpenLogContainerKernel::StartOpenLogContainer(
    /* [in] */ const KGuid& DiskId,
    /* [in] */ const KtlLogContainerId& LogContainerId,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _DiskId = DiskId;
    _Path = nullptr;
    _LogContainerId = LogContainerId;
    _ResultLogContainerPtr = &LogContainer;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogManagerKernel::AsyncOpenLogContainerKernel::OpenLogContainerAsync(
    /* [in] */ const KGuid& DiskId,
    /* [in] */ const KtlLogContainerId& LogContainerId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [out] */ KtlLogContainer::SPtr& LogContainer
)
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    _DiskId = DiskId;
    _Path = nullptr;
    _LogContainerId = LogContainerId;
    _ResultLogContainerPtr = &LogContainer;

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogManagerKernel::AsyncOpenLogContainerKernel::StartOpenLogContainer(
    /* [in] */ KString const & Path,
    /* [in] */ const KtlLogContainerId& LogContainerId,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    opensf::guid nullGUID = { 0 };
    
    _DiskId = nullGUID;
    _Path = &Path;
    _LogContainerId = LogContainerId;
    _ResultLogContainerPtr = &LogContainer;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogManagerKernel::AsyncOpenLogContainerKernel::OpenLogContainerAsync(
    /* [in] */ KString const & Path,
    /* [in] */ const KtlLogContainerId& LogContainerId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [out] */ KtlLogContainer::SPtr& LogContainer
)
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    opensf::guid nullGUID = { 0 };

    _DiskId = nullGUID;
    _Path = &Path;
    _LogContainerId = LogContainerId;
    _ResultLogContainerPtr = &LogContainer;

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogManagerKernel::AsyncOpenLogContainerKernel::OnReuse(
    )
{
    _BaseAsyncOpenLogContainer->Reuse();
    _BaseAsyncQueryLogIdContainer->Reuse();
}

void
KtlLogManagerKernel::AsyncOpenLogContainerKernel::OnCancel(
    )
{
    _BaseAsyncOpenLogContainer->Cancel();
    _BaseAsyncQueryLogIdContainer->Cancel();
    KTraceCancelCalled(this, false, false, 0);
}

KtlLogManagerKernel::AsyncOpenLogContainerKernel::AsyncOpenLogContainerKernel()
{
}

KtlLogManagerKernel::AsyncOpenLogContainerKernel::~AsyncOpenLogContainerKernel()
{
}

ktl::StatusCode
KtlLogManagerKernel::CreateAsyncOpenLogContainerContext(
    /* [out] */ AsyncOpenLogContainer::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogManagerKernel::AsyncOpenLogContainerKernel::SPtr context;

    KInvariant(_OverlayManager != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncOpenLogContainerKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _OverlayManager.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogManager = this;

    OverlayManagerBase::AsyncOpenLog::SPtr openLogContext;    
    status = _OverlayManager->CreateAsyncOpenLogContext(openLogContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    context->_BaseAsyncOpenLogContainer = down_cast<OverlayManager::AsyncOpenLogOverlay>(openLogContext);

    OverlayManagerBase::AsyncQueryLogId::SPtr queryLogIdContext;    
    status = _OverlayManager->CreateAsyncQueryLogIdContext(queryLogIdContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    context->_BaseAsyncQueryLogIdContainer = down_cast<OverlayManager::AsyncQueryLogIdOverlay>(queryLogIdContext);
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS);
}

//
// Delete log container
//
void
KtlLogManagerKernel::AsyncDeleteLogContainerKernel::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _Path = nullptr;
    _LogManager->ReleaseActivities();
    Complete(Status);
}

void
KtlLogManagerKernel::AsyncDeleteLogContainerKernel::DeleteLogContainerCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    DeleteLogContainerFSM(Async.Status());
}

void
KtlLogManagerKernel::AsyncDeleteLogContainerKernel::DeleteLogContainerFSM(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogManagerKernel::AsyncDeleteLogContainerKernel::DeleteLogContainerCompletion);

    KDbgCheckpointWDataInformational(KLoggerUtilities::ActivityIdFromStreamId(_LogContainerId),
                        "KtlLogManagerKernel::AsyncDeleteLogContainerKernel  StartDeleteLog", Status,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0,
                        (std::uint64_t)0);
                           
    if (! ktl::status::succeeded(Status))
    {
        KInvariant(_State != Initial);
        
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        DoComplete(Status);
        return;
    }
    
    switch (_State)
    {
        case Initial:
        {
            //
            // If empty guid passed then look it up from the file
            // itself
            //
            opensf::guid nullGuid = { 0 };
            if ((_LogContainerId.Get() == nullGuid) &&
                (_Path))
            {
                _State = LookupLogId;               
                _BaseAsyncQueryLogIdContainer->StartQueryLogId(_Path->AsView(), _LogContainerId, this, completion);
                
                break;
            }

            // Fall through
        }

        case LookupLogId:
        {
            _State = DeleteBaseLogContainer;
            //
            // Perform any mapping of log containers paths
            //
            std::int64_t logSize;
            std::uint32_t maximumNumberStreams;
            std::uint32_t maximumRecordSize;
            std::uint32_t flags;
            
            Status = _LogManager->_OverlayManager->MapSharedLogDefaultSettings(_DiskId,
                                                                               _Path,
                                                                               _LogContainerId,
                                                                               logSize,
                                                                               maximumNumberStreams,
                                                                               maximumRecordSize,
                                                                               flags);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, 0, 0);
                DoComplete(Status);
                return;
            }

            OverlayManager::AsyncDeleteLogOverlay::SPtr baseAsyncDeleteLogContainer =
                                                down_cast<OverlayManager::AsyncDeleteLogOverlay>(_BaseAsyncDeleteLogContainer);

            KDbgCheckpointWDataInformational(
                KLoggerUtilities::ActivityIdFromStreamId(_LogContainerId),
                "KtlLogManagerKernel::AsyncDeleteLogContainerKernel  StartDeleteLog", Status,
                (std::uint64_t)this,
                (std::uint64_t)baseAsyncDeleteLogContainer.RawPtr(),
                (std::uint64_t)0,
                (std::uint64_t)0);

            baseAsyncDeleteLogContainer->StartDeleteLog(_DiskId,
                                                         _Path.RawPtr(),
                                                         _LogContainerId,
                                                         this,
                                                         completion);

            break;
        }

        case DeleteBaseLogContainer:
        {
            DoComplete(Status);
            return;
        }
        
        default:
        {
            KInvariant(false);
        }
    }    
}

void
KtlLogManagerKernel::AsyncDeleteLogContainerKernel::OnStart(
    )
{
    _State = Initial;
    
    if (!_LogManager->TryAcquireActivities())
    {
        Complete(K_STATUS_SHUTDOWN_PENDING);
        return;
    }

#ifdef UPASSTHROUGH
    //
    // Ensure path name is not too long
    //
    ktl::StatusCode status;
    
    if (_Path != nullptr)
    {
        if (_Path->Length() > KtlLogManager::MaxPathnameLengthInChar-1)
        {
            status = STATUS_INVALID_PARAMETER;
            KTraceFailedAsyncRequest(status, this, _Path->Length(), KtlLogManager::MaxPathnameLengthInChar-1);
            DoComplete(status);
            return;
        }
    }
#endif
    
    DeleteLogContainerFSM(STATUS_SUCCESS);
}

void
KtlLogManagerKernel::AsyncDeleteLogContainerKernel::StartDeleteLogContainer(
    /* [in] */ const KGuid& DiskId,
    /* [in] */ const KtlLogContainerId& LogContainerId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _DiskId = DiskId;
    _Path = nullptr;
    _LogContainerId = LogContainerId;

    Start(ParentAsyncContext, CallbackPtr);
}

void
KtlLogManagerKernel::AsyncDeleteLogContainerKernel::StartDeleteLogContainer(
    /* [in] */ KString const & Path,
    /* [in] */ const KtlLogContainerId& LogContainerId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    opensf::guid nullGUID = { 0 };
    
    _DiskId = nullGUID;
    _Path = &Path;
    _LogContainerId = LogContainerId;

    Start(ParentAsyncContext, CallbackPtr);
}


#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogManagerKernel::AsyncDeleteLogContainerKernel::DeleteLogContainerAsync(
    /* [in] */ KString const & Path,
    /* [in] */ const KtlLogContainerId& LogContainerId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext)
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    opensf::guid nullGUID = { 0 };

    _DiskId = nullGUID;
    _Path = &Path;
    _LogContainerId = LogContainerId;

    status = co_await awaiter;
    co_return status;
}
#endif  

void
KtlLogManagerKernel::AsyncDeleteLogContainerKernel::OnReuse(
    )
{
    _BaseAsyncDeleteLogContainer->Reuse();
    _BaseAsyncQueryLogIdContainer->Reuse();
}

void
KtlLogManagerKernel::AsyncDeleteLogContainerKernel::OnCancel(
    )
{
    _BaseAsyncDeleteLogContainer->Cancel();
    _BaseAsyncQueryLogIdContainer->Cancel();
    KTraceCancelCalled(this, false, false, 0);
}

KtlLogManagerKernel::AsyncDeleteLogContainerKernel::AsyncDeleteLogContainerKernel()
{
}

KtlLogManagerKernel::AsyncDeleteLogContainerKernel::~AsyncDeleteLogContainerKernel()
{
}

ktl::StatusCode
KtlLogManagerKernel::CreateAsyncDeleteLogContainerContext(
    /* [out] */ AsyncDeleteLogContainer::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogManagerKernel::AsyncDeleteLogContainerKernel::SPtr context;

    KInvariant(_OverlayManager != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncDeleteLogContainerKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _OverlayManager.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogManager = this;
    
    status = _OverlayManager->CreateAsyncDeleteLogContext(context->_BaseAsyncDeleteLogContainer);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    OverlayManagerBase::AsyncQueryLogId::SPtr queryLogIdContext;    
    status = _OverlayManager->CreateAsyncQueryLogIdContext(queryLogIdContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    context->_BaseAsyncQueryLogIdContainer = down_cast<OverlayManager::AsyncQueryLogIdOverlay>(queryLogIdContext);
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS);
}

//
// enumerate log containers
//
void
KtlLogManagerKernel::AsyncEnumerateLogContainersKernel::LogContainersEnumerated(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    _LogManager->ReleaseActivities();
    
    Complete(status);
}

void
KtlLogManagerKernel::AsyncEnumerateLogContainersKernel::OnStart(
    )
{
    if (!_LogManager->TryAcquireActivities())
    {
        Complete(K_STATUS_SHUTDOWN_PENDING);
        return;
    }

    KAsyncContextBase::CompletionCallback completion(this, &KtlLogManagerKernel::AsyncEnumerateLogContainersKernel::LogContainersEnumerated);
    _BaseAsyncEnumerateLogs->StartEnumerateLogs(_DiskId,
                                                        *_LogIdArray,
                                                        this,
                                                        completion);
}

void
KtlLogManagerKernel::AsyncEnumerateLogContainersKernel::StartEnumerateLogContainers(
    /* [in] */ const KGuid& DiskId,
    /* [out] */ KArray<KtlLogContainerId>& LogIdArray,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _DiskId = DiskId;
    _LogIdArray = &LogIdArray;

    Start(ParentAsyncContext, CallbackPtr);
}

void
KtlLogManagerKernel::AsyncEnumerateLogContainersKernel::OnReuse(
    )
{
    _BaseAsyncEnumerateLogs->Reuse();
}

void
KtlLogManagerKernel::AsyncEnumerateLogContainersKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
    _BaseAsyncEnumerateLogs->Cancel();
}

KtlLogManagerKernel::AsyncEnumerateLogContainersKernel::AsyncEnumerateLogContainersKernel()
{
}

KtlLogManagerKernel::AsyncEnumerateLogContainersKernel::~AsyncEnumerateLogContainersKernel()
{
}

ktl::StatusCode
KtlLogManagerKernel::CreateAsyncEnumerateLogContainersContext(
    /* [out] */ AsyncEnumerateLogContainers::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogManagerKernel::AsyncEnumerateLogContainersKernel::SPtr context;

    KInvariant(_OverlayManager != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncEnumerateLogContainersKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _OverlayManager.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogManager = this;
    
    OverlayManagerBase::AsyncEnumerateLogs::SPtr enumerateLogsContext;
    
    status = _OverlayManager->CreateAsyncEnumerateLogsContext(enumerateLogsContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_BaseAsyncEnumerateLogs = down_cast<OverlayManager::AsyncEnumerateLogsOverlay>(enumerateLogsContext);  

    Context = context.RawPtr();
    
    return(STATUS_SUCCESS);
}

//
// Configure
//
void
KtlLogManagerKernel::AsyncConfigureContextKernel::ConfigureCompleted(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status;

    status = Async.Status();
        
    _InBuffer = nullptr;
    
    _LogManager->ReleaseActivities();
    
    Complete(status);
}

void
KtlLogManagerKernel::AsyncConfigureContextKernel::OnStart(
    )
{
    if (!_LogManager->TryAcquireActivities())
    {
        Complete(K_STATUS_SHUTDOWN_PENDING);
        return;
    }

#ifdef UPASSTHROUGH
    if (! _InBuffer)
    {
        //
        // If user didn't pass an input buffer then build an empty one
        //
        ktl::StatusCode status = KBuffer::Create(0, _InBuffer, GetThisAllocator());
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;
        }
    }
#endif
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogManagerKernel::AsyncConfigureContextKernel::ConfigureCompleted);
        
    _BaseAsyncConfigureContext->StartConfigure(_Code,
                                      _InBuffer.RawPtr(),
                                      *_Result,
                                      *_OutBuffer,
                                      this,
                                      completion);
}

void
KtlLogManagerKernel::AsyncConfigureContextKernel::StartConfigure(
    /* [in] */ std::uint32_t Code,
    /* [in][optional] */ KBuffer* const InBuffer,
    /* [out] */ std::uint32_t& Result,
    /* [out] */ KBuffer::SPtr& OutBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _Code = Code;
    _InBuffer = InBuffer;
    _Result = &Result;
    _OutBuffer = &OutBuffer;
    *_OutBuffer = nullptr;
        
    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogManagerKernel::AsyncConfigureContextKernel::OnReuse(
    )
{
    _InBuffer = nullptr;
    _OutBuffer = NULL;
    _BaseAsyncConfigureContext->Reuse();
}

void
KtlLogManagerKernel::AsyncConfigureContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
    _BaseAsyncConfigureContext->Cancel();
}

KtlLogManagerKernel::AsyncConfigureContextKernel::AsyncConfigureContextKernel()
{
}

KtlLogManagerKernel::AsyncConfigureContextKernel::~AsyncConfigureContextKernel()
{
}

ktl::StatusCode
KtlLogManagerKernel::CreateAsyncConfigureContext(
    /* [out] */ AsyncConfigureContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogManagerKernel::AsyncConfigureContextKernel::SPtr context;

    KInvariant(_OverlayManager != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncConfigureContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _OverlayManager.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    
    status = _OverlayManager->CreateAsyncConfigureContext(context->_BaseAsyncConfigureContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    
    context->_LogManager = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}
