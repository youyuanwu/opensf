// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ktlloggerktl.h"
import opensf.ktl.trace;
#include "Common/BoundedString.h"

import std;

using namespace KtlLogger;

const std::uint32_t KtlLogContainer::MaxAliasLength;

//
// KtlLoggerInitializationContext
//
void
KtlLoggerInitializationContext::OnCompleted(
    )
{
    _LogManager = nullptr;
    _LogContainer = nullptr;
    _ConfigureAsync = nullptr;
    _InBuffer = nullptr;
    _OutBuffer = nullptr;
}

void
KtlLoggerInitializationContext::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &KtlLoggerInitializationContext::OperationCompletion);

    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        TraceError(__LINE__, Status);
    }

    switch (_State)
    {
        case Initial:
        {
            KAsyncServiceBase::OpenCompletionCallback openCompletion(this, &KtlLoggerInitializationContext::OpenCloseCompletion);

            _LogManager = nullptr;
            _LogContainer = nullptr;

            if (_UseInprocLogger)
            {
                Status = KtlLogManager::CreateInproc(GetThisAllocationTag(), GetThisAllocator(), _LogManager);
            } else {
                Status = KtlLogManager::CreateDriver(GetThisAllocationTag(), GetThisAllocator(), _LogManager);
            }
            
            if (! ktl::status::succeeded(Status))
            {               
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                TraceError(__LINE__, Status);
                Complete(Status);
                return;
            }

            _State = OpenLogManagerX;
            Status = _LogManager->StartOpenLogManager(this,
                                                     openCompletion);
            if (! ktl::status::succeeded(Status))
            {               
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                TraceError(__LINE__, Status);
                Complete(Status);
                return;
            }
            break;
        }
        
        case OpenLogManagerX:
        {
            if (! ktl::status::succeeded(Status))
            {
                TraceError(__LINE__, Status);
                Complete(Status);
                return;
            }

            //
            // Beyond this point all failures must goto
            // StartCleanupOnError
            //
            
            Status = _LogManager->CreateAsyncConfigureContext(_ConfigureAsync);
            if (! ktl::status::succeeded(Status))
            {               
                KTraceFailedAsyncRequest(Status, this, _State, 0);              
                TraceError(__LINE__, Status);
                goto StartCleanupOnError;
            }

            Status = KBuffer::Create(sizeof(KtlLogManager::MemoryThrottleLimits), _InBuffer, GetThisAllocator());
            if (! ktl::status::succeeded(Status))
            {               
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                TraceError(__LINE__, Status);
                goto StartCleanupOnError;
            }
            
            KtlLogManager::MemoryThrottleLimits* memoryThrottleLimits = (KtlLogManager::MemoryThrottleLimits*)_InBuffer->GetBuffer();
            *memoryThrottleLimits = _MemoryLimits;

            KDbgCheckpointWDataInformational(0,
                                "ConfigureMemoryThrottleLimits", Status,
                                (std::uint64_t)(memoryThrottleLimits->WriteBufferMemoryPoolMax),
                                (std::uint64_t)(memoryThrottleLimits->WriteBufferMemoryPoolMin),
                                (std::uint64_t)(memoryThrottleLimits->WriteBufferMemoryPoolPerStream),
                                (std::uint64_t)((100000000 * memoryThrottleLimits->PeriodicFlushTimeInSec) +
                                           memoryThrottleLimits->PeriodicTimerIntervalInSec));


            _State = ConfigureThrottleSettings3;
            _ConfigureAsync->StartConfigure(KtlLogManager::ConfigureCode::ConfigureMemoryThrottleLimits3,
                                            _InBuffer.RawPtr(),
                                            _Result,
                                            _OutBuffer,
                                            this,
                                            completion);
            break;
        }
        
        case ConfigureThrottleSettings3:
        {
            if (! ktl::status::succeeded(Status))
            {
                //
                // If ConfigureMemoryThrottleLimits3 failed then we may
                // have an older driver. In this case retry with the
                // older ConfigureMemoryThrottleLimits2
                //
                _State = ConfigureThrottleSettings2;
                _ConfigureAsync->StartConfigure(KtlLogManager::ConfigureCode::ConfigureMemoryThrottleLimits2,
                                                _InBuffer.RawPtr(),
                                                _Result,
                                                _OutBuffer,
                                                this,
                                                completion);
                break;
            }

            goto ConfigureThrottleSettings;
        }

        case ConfigureThrottleSettings2:
        {
            if (! ktl::status::succeeded(Status))
            {
                //
                // If ConfigureMemoryThrottleLimits2 failed then we may
                // have an older driver. In this case retry with the
                // older ConfigureMemoryThrottleLimits
                //
                _State = ConfigureThrottleSettings;
                _ConfigureAsync->Reuse();
                _ConfigureAsync->StartConfigure(KtlLogManager::ConfigureCode::ConfigureMemoryThrottleLimits,
                                                _InBuffer.RawPtr(),
                                                _Result,
                                                _OutBuffer,
                                                this,
                                                completion);
                break;
            }
            
            // Fall through
        }
        
        case ConfigureThrottleSettings:
        {
ConfigureThrottleSettings:          
            if (! ktl::status::succeeded(Status))
            {               
                TraceError(__LINE__, Status);
                goto StartCleanupOnError;
            }

            Status = KBuffer::Create(sizeof(KtlLogManager::AcceleratedFlushLimits), _InBuffer, GetThisAllocator());
            if (! ktl::status::succeeded(Status))
            {               
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                TraceError(__LINE__, Status);
                goto StartCleanupOnError;
            }
            
            KtlLogManager::AcceleratedFlushLimits* accelerateFlushLimits = (KtlLogManager::AcceleratedFlushLimits*)_InBuffer->GetBuffer();
            *accelerateFlushLimits = _AccelerateFlushLimits;
            
            _State = ConfigureAccelerateFlushSettings;
            _ConfigureAsync->Reuse();
            _ConfigureAsync->StartConfigure(KtlLogManager::ConfigureCode::ConfigureAcceleratedFlushLimits,
                                            _InBuffer.RawPtr(),
                                            _Result,
                                            _OutBuffer,
                                            this,
                                            completion);
            break;

            
        }

        case ConfigureAccelerateFlushSettings:
        {            
            if (! ktl::status::succeeded(Status))
            {               
                TraceError(__LINE__, Status);
                goto StartCleanupOnError;
            }
            
            _InBuffer = nullptr;
            _OutBuffer = nullptr;
            _ConfigureAsync->Reuse();
            
            Status = KBuffer::Create(sizeof(KtlLogManager::SharedLogContainerSettings), _InBuffer, GetThisAllocator());
            if (! ktl::status::succeeded(Status))
            {               
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                TraceError(__LINE__, Status);
                goto StartCleanupOnError;
            }

            KtlLogManager::SharedLogContainerSettings* sharedLogSettings = (KtlLogManager::SharedLogContainerSettings*)_InBuffer->GetBuffer();
            *sharedLogSettings = _SharedLogSettings;            

            KDbgPrintfInformational("Configure shared log %ws LogId %08x-%04x-%04x-%02x%02x%02x%02x%02x%02x%02x%02x \n",
                sharedLogSettings->Path, 
                sharedLogSettings->LogContainerId.Get().Data1, 
                sharedLogSettings->LogContainerId.Get().Data2, 
                sharedLogSettings->LogContainerId.Get().Data3, 
                sharedLogSettings->LogContainerId.Get().Data4[0],
                sharedLogSettings->LogContainerId.Get().Data4[1],
                sharedLogSettings->LogContainerId.Get().Data4[2],
                sharedLogSettings->LogContainerId.Get().Data4[3],
                sharedLogSettings->LogContainerId.Get().Data4[4],
                sharedLogSettings->LogContainerId.Get().Data4[5],
                sharedLogSettings->LogContainerId.Get().Data4[6],
                sharedLogSettings->LogContainerId.Get().Data4[7]);
            
            KDbgCheckpointWDataInformational(0,
                                "ConfigureSharedLogSettings", Status,
                                (std::uint64_t)sharedLogSettings->LogContainerId.Get().Data1,
                                (std::uint64_t)sharedLogSettings->LogSize,
                                (std::uint64_t)((100000000 * sharedLogSettings->MaximumNumberStreams) +
                                            sharedLogSettings->MaximumRecordSize),
                                (std::uint64_t)0);

            //
            // For now, skip the shared log destaging step as this has
            // been causing random bugchecks.
            //
#if 0
            _State = ConfigureSharedLog;
#else
            _State = CloseSharedLog;
#endif
            _ConfigureAsync->StartConfigure(KtlLogManager::ConfigureCode::ConfigureSharedLogContainerSettings,
                                            _InBuffer.RawPtr(),
                                            _Result,
                                            _OutBuffer,
                                            this,
                                            completion);
            break;
        }
        
        case ConfigureSharedLog:
        {
            KtlLogManager::AsyncOpenLogContainer::SPtr openLogContainer;
            
            if (! ktl::status::succeeded(Status))
            {
                goto StartCleanupOnError;
            }
            
            _State = OpenSharedLog;

            Status = _LogManager->CreateAsyncOpenLogContainerContext(openLogContainer);
            if (! ktl::status::succeeded(Status))
            {               
                KTraceFailedAsyncRequest(Status, this, _State, 0);

                //
                // Failing to open the log container is not a fatal
                // problem and can be ignored.
                //
                Status = STATUS_SUCCESS;
                goto StartCleanupOnError;
            }

            //
            // Map shared log guid to default if need be
            //
            static const KGuid guidNull(0x00000000, 0x0000, 0x0000, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00);
            static const KGuid guidSharedLogDefault(0x3CA2CCDA, 0xDD0F, 0x49c8, 0xA7, 0x41, 0x62, 0xAA, 0xC0, 0xD4, 0xEB, 0x62);
            KGuid guidSharedLog;

            if (_SharedLogSettings.LogContainerId.Get() == guidNull)
            {
                guidSharedLog = guidSharedLogDefault;
            }
            else 
            {
                guidSharedLog = _SharedLogSettings.LogContainerId.Get();
            }

            //
            // Map shared log path to default if need be
            //
            KString::SPtr path;
            if (*_SharedLogSettings.Path == 0)
            {
                Status = KString::Create(path, GetThisAllocator(), WorkDirectoryCapacity);
                if (!ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    
                    //
                    // Failing to open the log container is not a fatal
                    // problem and can be ignored.
                    //
                    Status = STATUS_SUCCESS;
                    goto StartCleanupOnError;
                }

#if defined(PLATFORM_UNIX)
                Status = path;
#else
                Status = path->Concat(L"\\??\\");
#endif
                if (!ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    
                    //
                    // Failing to open the log container is not a fatal
                    // problem and can be ignored.
                    //
                    Status = STATUS_SUCCESS;
                    goto StartCleanupOnError;
                }

                Status = path->Concat(_NodeWorkDirectory);
                if (!ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    
                    //
                    // Failing to open the log container is not a fatal
                    // problem and can be ignored.
                    //
                    Status = STATUS_SUCCESS;
                    goto StartCleanupOnError;
                }

                Status = path->Concat(L"\\ReplicatorLog\\ReplicatorShared.log");
                if (!ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    
                    //
                    // Failing to open the log container is not a fatal
                    // problem and can be ignored.
                    //
                    Status = STATUS_SUCCESS;
                    goto StartCleanupOnError;
                }
            }
            else 
            {
                path = KString::Create(_SharedLogSettings.Path,
                                       GetThisAllocator());
                
                if (path == nullptr)
                {
                    Status = STATUS_INSUFFICIENT_RESOURCES;
                    KTraceFailedAsyncRequest(Status, this, _State, 0);

                    //
                    // Failing to open the log container is not a fatal
                    // problem and can be ignored.
                    //
                    Status = STATUS_SUCCESS;
                    goto StartCleanupOnError;
                }

            }

            KDbgPrintfInformational("Try destage shared log %ws LogId %08x-%04x-%04x-%02x%02x%02x%02x%02x%02x%02x%02x \n", static_cast<wchar_t *>(*path),
                guidSharedLog.Data1, 
                guidSharedLog.Data2, 
                guidSharedLog.Data3, 
                guidSharedLog.Data4[0],
                guidSharedLog.Data4[1],
                guidSharedLog.Data4[2],
                guidSharedLog.Data4[3],
                guidSharedLog.Data4[4],
                guidSharedLog.Data4[5],
                guidSharedLog.Data4[6],
                guidSharedLog.Data4[7]);
            
            openLogContainer->StartOpenLogContainer(*path,
                                                    guidSharedLog,
                                                    _LogContainer,
                                                    this,
                                                    completion);

            
            break;
        }
        
        case OpenSharedLog:
        {
            if (! ktl::status::succeeded(Status))
            {               
                //
                // Failing to open the log container is not a fatal
                // problem and can be ignored.
                //
                Status = STATUS_SUCCESS;
                goto StartCleanupOnError;
            }
            
            _State = CloseSharedLog;
            
            KtlLogContainer::CloseCompletionCallback containerCloseCompletion(this, &KtlLoggerInitializationContext::CloseContainerCompletion);
            _LogContainer->StartClose(this,
                                      containerCloseCompletion);
            
            break;
        }

        case CloseSharedLog:
        {
            // When destaging is disabled, Status is the shared-log configuration result.
StartCleanupOnError:
            _State = CloseLogManagerX;

            _FinalStatus = Status;
            
            KAsyncServiceBase::CloseCompletionCallback closeCompletion(this, &KtlLoggerInitializationContext::OpenCloseCompletion);            
            Status = _LogManager->StartCloseLogManager(this,
                                                       closeCompletion);
            
            if (! ktl::status::succeeded(Status))
            {
                //
                // In this case we aren't able to close the log
                // manager so it will get cleaned up when the process
                // dies
                //
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                TraceError(__LINE__, Status);
                Complete(Status);
                return;
            }
            break;
        }

        case CloseLogManagerX:
        {
            Complete(_FinalStatus);
            break;
        }
        
        default:
        {
            KInvariant(false);
        }
    }    
}

void
KtlLoggerInitializationContext::CloseContainerCompletion(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KtlLogContainer& LogContainer,
    /* [in] */ ktl::StatusCode Status
    )
{
    static_cast<void>(Parent);
    static_cast<void>(LogContainer);

    FSMContinue(Status);
}    

void KtlLoggerInitializationContext::OpenCloseCompletion(
    /* [in] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncServiceBase& Async,
    /* [in] */ ktl::StatusCode Status)
{
    static_cast<void>(ParentAsync);
    static_cast<void>(Async);
    FSMContinue(Status);
}

void
KtlLoggerInitializationContext::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    FSMContinue(status); 
}

void
KtlLoggerInitializationContext::OnStart(
    )
{
    if (! ktl::status::succeeded(_FinalStatus))
    {
        Complete(_FinalStatus);
        return;
    }
    
    _State = Initial;

    FSMContinue(STATUS_SUCCESS);   
}

void
KtlLoggerInitializationContext::StartInitializeKtlLogger(
    /* [in] */ bool UseInprocLogger,
    /* [in] */ KtlLogManager::MemoryThrottleLimits& MemoryLimits,
    /* [in] */ KtlLogManager::AcceleratedFlushLimits& AccelerateFlushLimits,
    /* [in] */ KtlLogManager::SharedLogContainerSettings& SharedLogSettings,
    /* [in] */ wchar_t const * NodeWorkDirectory,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _UseInprocLogger = UseInprocLogger;
    _MemoryLimits = MemoryLimits;
    _AccelerateFlushLimits = AccelerateFlushLimits;
    _SharedLogSettings = SharedLogSettings;

    if (!Common::CopyToFixedBuffer(_NodeWorkDirectory, NodeWorkDirectory))
    {
        _FinalStatus = STATUS_INVALID_PARAMETER;
        TraceDirectoryError(__LINE__, NodeWorkDirectory == nullptr);
    } else {
        _FinalStatus = STATUS_SUCCESS;
    }

    Start(ParentAsyncContext, CallbackPtr);
}

void
KtlLoggerInitializationContext::OnReuse(
    )
{
}

void
KtlLoggerInitializationContext::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

KtlLoggerInitializationContext::KtlLoggerInitializationContext()
{
}

KtlLoggerInitializationContext::~KtlLoggerInitializationContext()
{
}

ktl::StatusCode
KtlLoggerInitializationContext::Create(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ KtlLoggerNode* KtlLoggerNode,
    /* [out] */ KtlLoggerInitializationContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLoggerInitializationContext::SPtr context;

    
    context = _new(AllocationTag, Allocator) KtlLoggerInitializationContext();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, nullptr, AllocationTag, 0);
        return(status);
        
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_KtlLoggerNode = KtlLoggerNode;
    
    Context = std::move(context);
    
    return(STATUS_SUCCESS); 
}

