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
// KtlLogContainer Implementation
//
//************************************************************************************

const std::uint32_t KtlLogContainerKernel::OverlayLinkageOffset = FIELD_OFFSET(KtlLogContainerKernel, _OverlayContainerEntry);

KtlLogContainerKernel::KtlLogContainerKernel(
    /* [in] */ KtlLogContainerId LogContainerId,
    /* [in] */ KGuid DiskId
    )  : _ContextList(ActiveContext::_LinkOffset)
{
    ktl::StatusCode status;

    _LogContainerId = LogContainerId;
    _DiskId = DiskId;
    _BaseLogContainer = nullptr;
#if defined(UDRIVER) || defined(KDRIVER)
    _ObjectId = 0;
#endif
    _IsClosed = false;

    status = CreateAsyncCloseContext(_AutoCloseContext);
    if ( ! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }       
}

KtlLogContainerKernel::~KtlLogContainerKernel()
{
}

//
// IsFunctional()
//
bool
KtlLogContainerKernel::IsFunctional(
    )
{
    return(true);
}

ktl::StatusCode
KtlLogContainerKernel::AddActiveContext(
    /* [in] */ ActiveContext& Context
)
{
    ktl::StatusCode status = STATUS_SUCCESS;
    
    K_LOCK_BLOCK(_ThisLock)
    {
        KInvariant(! _ContextList.IsOnList(&Context));
        
        //
        // Container is already closed, we don't want to move forward here
        //
        if (_IsClosed)
        {
            status = STATUS_OBJECT_NO_LONGER_EXISTS;
            KDbgCheckpointWData(0, "Container Already Closed", status,
                                (std::uint64_t)Context.GetMarshaller()->GetRequestId(),
                                (std::uint64_t)this,
                                (std::uint64_t)&Context,
                                (std::uint64_t)Context.GetMarshaller());
            return(status);
        }

        if (Context.IsCancelled())
        {
            status = STATUS_CANCELLED;
            KDbgCheckpointWData(0, "Context Already Cancelled", status,
                                (std::uint64_t)Context.GetMarshaller()->GetRequestId(),
                                (std::uint64_t)this,
                                (std::uint64_t)&Context,
                                (std::uint64_t)Context.GetMarshaller());
            return(status);
        }
        
        //
        // Put the request on the list
        //
        _ContextList.Add(&Context);
        status = STATUS_SUCCESS;
    }
    
    return(status);
}

bool
KtlLogContainerKernel::RemoveActiveContextNoSpinLock(
    /* [in] */ ActiveContext& Context
)
{
    bool b;

    //
    // NOTE: This routine assumes that the caller holds the spinlock
    //
    
    b = _ContextList.Remove(&Context);
    
    return(b);
}

bool
KtlLogContainerKernel::RemoveActiveContext(
    /* [in] */ ActiveContext& Context
)
{
    bool b = false;

    K_LOCK_BLOCK(_ThisLock)
    {
        b = _ContextList.Remove(&Context);
    }
    
    return(b);
}

void
KtlLogContainerKernel::SetCancelFlag(
    /* [in] */ ActiveContext& Context
)
{
    K_LOCK_BLOCK(_ThisLock)
    {
        Context.SetCancelFlag();
    }   
}

//
// Create Log Stream
//
void
KtlLogContainerKernel::AsyncCreateLogStreamContextKernel::OnCompleted(
    )
{   
#ifdef UPASSTHROUGH
    if (_IsOnActiveList)
    {
        bool b = _LogContainer->RemoveActiveContext(_ActiveContext);
        KInvariant(b);
    }
#endif
    
#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log container here so that destructor for
    // log container will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log container is cleaned up before
    // the request completes
    //
    _LogContainer = nullptr;
#endif
    
    _BaseAsyncCreateLogStream = nullptr;
    _LogStream = nullptr;
    
    _LogStreamAlias = nullptr;
    _Path = nullptr;
}

void
KtlLogContainerKernel::AsyncCreateLogStreamContextKernel::LogStreamCreateFSM(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogContainerKernel::AsyncCreateLogStreamContextKernel::LogStreamCreateCompletion);

    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        Complete(Status);
        return;
    }
    
    switch (_State)
    {
        case Initial:
        {
            _State = CreateStream;

            if ((_LogStreamAlias != nullptr) && (_LogStreamAlias->Length() > KtlLogContainer::MaxAliasLength))
            {
                Status = STATUS_NAME_TOO_LONG;
                
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                Complete(Status);               
                return;             
            }

            
            _LogStream = _new(GetThisAllocationTag(), GetThisAllocator()) KtlLogStreamKernel(
                                                               *_LogContainer,
                                                               _LogContainer->_DiskId,
                                                               _LogContainer->_BaseLogContainer->QueryUserRecordSystemMetadataOverhead());
            if (! _LogStream)
            {
                Status = STATUS_INSUFFICIENT_RESOURCES;
                KTraceOutOfMemory( 0, Status, 0, 0, 0);
                Complete(Status);               
                return;             
            }
            
            Status = _LogStream->Status();
            if (! ktl::status::succeeded(Status))
            {               
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                Complete(Status);               
                return;
            }   

            Status = _LogStream->_WriteIC->SetComponentName(L"KernelWrite", _LogStreamId.Get());
            if (! ktl::status::succeeded(Status))
            {               
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                Complete(Status);               
                return;
            }   
            
            OverlayLog::AsyncCreateLogStreamContext::SPtr asyncCreateLogStreamContext;

            Status = _LogContainer->_BaseLogContainer->CreateAsyncCreateLogStreamContext(asyncCreateLogStreamContext);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                Complete(Status);               
                return;
            }

            //
            // If path specified then extract its disk id
            //
            KGuid diskId;
            
            if (_Path)
            {
                Status = _LogContainer->_BaseLogContainer->GetOverlayManager()->MapPathToDiskId(*_Path,
                                                                                                diskId);
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    Complete(Status);               
                    return;
                }
            } else {
                diskId = _LogContainer->_DiskId;
            }
            
            _BaseAsyncCreateLogStream = down_cast<OverlayLog::AsyncCreateLogStreamContextOverlay>(asyncCreateLogStreamContext);            
            _BaseAsyncCreateLogStream->StartCreateLogStream(_LogStreamId,
                                                            _LogStreamType,
                                                            diskId,
                                                            _Path.RawPtr(),
                                                            _MaximumRecordSize,
                                                            _MaximumStreamSize,
                                                            _MaximumMetaDataLength,
                                                            _LogStreamAlias.RawPtr(),
                                                            _Flags,
                                                            _LogStream->_BaseLogStream,
                                                            this,
                                                            completion);

            break;
        }

        case CreateStream:
        {
            _LogStream->_BaseLogStream->AddKtlLogStream(*_LogStream);
            
            _LogStream->_LogStreamId = _LogStreamId;
            
            _LogStream->_WriteIC->SetReportFrequency(KInstrumentedComponent::DefaultReportFrequency);
            
            (*_ResultLogStreamPtr) = std::move(reinterpret_cast<KtlLogStream::SPtr&>(_LogStream));

            Complete(STATUS_SUCCESS);   
            return;
        }
        
        default:
        {
            KInvariant(false);
        }
    }    
}

void
KtlLogContainerKernel::AsyncCreateLogStreamContextKernel::LogStreamCreateCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    LogStreamCreateFSM(status); 
}

void
KtlLogContainerKernel::AsyncCreateLogStreamContextKernel::OnStart(
    )
{
    KInvariant(_State == Initial);

#ifdef UPASSTHROUGH
    _IsOnActiveList = false;
    ktl::StatusCode status = _LogContainer->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;

    opensf::guid guidNull = { 0 };

    //
    // Validate log stream id is not null
    //
    if (_LogStreamId.Get() == guidNull)
    {
        status = STATUS_INVALID_PARAMETER;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //
    // Validate the log stream type
    //
    if ((_LogStreamType != KtlLogInformation::KtlLogDefaultStreamType()) &&
        (_LogStreamType != KLogicalLogInformation::GetLogicalLogStreamType()))
    {
        status = STATUS_INVALID_PARAMETER;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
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
    
    LogStreamCreateFSM(STATUS_SUCCESS);   
}

void
KtlLogContainerKernel::AsyncCreateLogStreamContextKernel::StartCreateLogStream(
    /* [in] */ const KtlLogStreamId& LogStreamId,
    /* [in][optional] */ const KString::CSPtr& LogStreamAlias,
    /* [in][optional] */ const KString::CSPtr& Path,
    /* [in][optional] */ KBuffer::SPtr& SecurityDescriptor,
    /* [in] */ std::uint32_t MaximumMetaDataLength,
    /* [in] */ std::int64_t MaximumStreamSize,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [out] */ KtlLogStream::SPtr& LogStream,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Version with LogStreamType parameter should be used instead
    //
    KInvariant(false);
#endif
    _State = Initial;

    _LogStreamId = LogStreamId;
    _LogStreamType = KtlLogInformation::KtlLogDefaultStreamType();
    _LogStreamAlias = LogStreamAlias;
    _Path = Path;
    _SecurityDescriptor = SecurityDescriptor;   
    _MaximumMetaDataLength = MaximumMetaDataLength;
    _MaximumStreamSize = MaximumStreamSize;
    _MaximumRecordSize = MaximumRecordSize;
    _Flags = 0;
    _ResultLogStreamPtr = &LogStream;

    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogContainerKernel::AsyncCreateLogStreamContextKernel::StartCreateLogStream(
    /* [in] */ const KtlLogStreamId& LogStreamId,
    /* [in] */ const KtlLogStreamType& LogStreamType,
    /* [in][optional] */ const KString::CSPtr& LogStreamAlias,
    /* [in][optional] */ const KString::CSPtr& Path,
    /* [in][optional] */ KBuffer::SPtr& SecurityDescriptor,
    /* [in] */ std::uint32_t MaximumMetaDataLength,
    /* [in] */ std::int64_t MaximumStreamSize,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [out] */ KtlLogStream::SPtr& LogStream,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Version with LogStreamType and flags parameter should be used instead
    //
    KInvariant(false);
#endif
    _State = Initial;
    
    _LogStreamId = LogStreamId;
    _LogStreamType = LogStreamType;
    _LogStreamAlias = LogStreamAlias;
    _Path = Path;
    _SecurityDescriptor = SecurityDescriptor;   
    _MaximumMetaDataLength = MaximumMetaDataLength;
    _MaximumStreamSize = MaximumStreamSize;
    _MaximumRecordSize = MaximumRecordSize;
    _Flags = 0;
    _ResultLogStreamPtr = &LogStream;

    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogContainerKernel::AsyncCreateLogStreamContextKernel::StartCreateLogStream(
    /* [in] */ const KtlLogStreamId& LogStreamId,
    /* [in] */ const KtlLogStreamType& LogStreamType,
    /* [in][optional] */ const KString::CSPtr& LogStreamAlias,
    /* [in][optional] */ const KString::CSPtr& Path,
    /* [in][optional] */ KBuffer::SPtr& SecurityDescriptor,
    /* [in] */ std::uint32_t MaximumMetaDataLength,
    /* [in] */ std::int64_t MaximumStreamSize,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [in] */ std::uint32_t Flags,
    /* [out] */ KtlLogStream::SPtr& LogStream,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _State = Initial;
    
    _LogStreamId = LogStreamId;
    _LogStreamType = LogStreamType;
    _LogStreamAlias = LogStreamAlias;
    _Path = Path;
    _SecurityDescriptor = SecurityDescriptor;
    _MaximumMetaDataLength = MaximumMetaDataLength;
    _MaximumStreamSize = MaximumStreamSize;
    _MaximumRecordSize = MaximumRecordSize;
    _Flags = Flags;
    _ResultLogStreamPtr = &LogStream;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogContainerKernel::AsyncCreateLogStreamContextKernel::CreateLogStreamAsync(
    /* [in] */ const KtlLogStreamId& LogStreamId,
    /* [in] */ const KtlLogStreamType& LogStreamType,
    /* [in][optional] */ const KString::CSPtr& LogStreamAlias,
    /* [in][optional] */ const KString::CSPtr& Path,
    /* [in][optional] */ KBuffer::SPtr& SecurityDescriptor,
    /* [in] */ std::uint32_t MaximumMetaDataLength,
    /* [in] */ std::int64_t MaximumStreamSize,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [in] */ std::uint32_t Flags,
    /* [out] */ KtlLogStream::SPtr& LogStream,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
)
{
    _State = Initial;
        
    _LogStreamId = LogStreamId;
    _LogStreamType = LogStreamType;
    _LogStreamAlias = LogStreamAlias;
    _Path = Path;
    _SecurityDescriptor = SecurityDescriptor;
    _MaximumMetaDataLength = MaximumMetaDataLength;
    _MaximumStreamSize = MaximumStreamSize;
    _MaximumRecordSize = MaximumRecordSize;
    _Flags = Flags;
    _ResultLogStreamPtr = &LogStream;
    _State = Initial;

    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);
    
    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogContainerKernel::AsyncCreateLogStreamContextKernel::OnReuse(
    )
{
}

void
KtlLogContainerKernel::AsyncCreateLogStreamContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetMarshaller()->GetRequestId());
    _BaseAsyncCreateLogStream->Cancel();
}

KtlLogContainerKernel::AsyncCreateLogStreamContextKernel::AsyncCreateLogStreamContextKernel()
{
}

KtlLogContainerKernel::AsyncCreateLogStreamContextKernel::~AsyncCreateLogStreamContextKernel()
{
}

ktl::StatusCode
KtlLogContainerKernel::CreateAsyncCreateLogStreamContext(
    /* [out] */ AsyncCreateLogStreamContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogContainerKernel::AsyncCreateLogStreamContextKernel::SPtr context;

    KInvariant(_BaseLogContainer != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncCreateLogStreamContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogContainer.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
        
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogContainer = this;

    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

//
// Delete log stream
//
void
KtlLogContainerKernel::AsyncDeleteLogStreamContextKernel::OnCompleted(
    )
{
#ifdef UPASSTHROUGH
    if (_IsOnActiveList)
    {
        bool b = _LogContainer->RemoveActiveContext(_ActiveContext);
        KInvariant(b);
    }
#endif
    
#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log container here so that destructor for
    // log container will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log container is cleaned up before
    // the request completes
    //
    _LogContainer = nullptr;
#endif
    _BaseAsyncDeleteLogStream = nullptr;
}

void
KtlLogContainerKernel::AsyncDeleteLogStreamContextKernel::LogStreamDeleted(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    KDbgCheckpointWDataInformational(KLoggerUtilities::ActivityIdFromStreamId(_LogStreamId), "AsyncDeleteStreamContextKernel Deleted", status,
                        (std::uint64_t)0,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0);
    
    Complete(status);   
}

void
KtlLogContainerKernel::AsyncDeleteLogStreamContextKernel::OnStart(
    )
{
    ktl::StatusCode status;
    
#ifdef UPASSTHROUGH
    _IsOnActiveList = false;
    status = _LogContainer->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
#endif
    
    status = _LogContainer->_BaseLogContainer->CreateAsyncDeleteLogStreamContext(_BaseAsyncDeleteLogStream);
    if (! ktl::status::succeeded(status))
    {       
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    KDbgCheckpointWDataInformational(KLoggerUtilities::ActivityIdFromStreamId(_LogStreamId), "AsyncDeleteStreamContextKernel", status,
                        (std::uint64_t)0,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0);
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogContainerKernel::AsyncDeleteLogStreamContextKernel::LogStreamDeleted);
    _BaseAsyncDeleteLogStream->StartDeleteLogStream(_LogStreamId,
                                                    this,
                                                    completion);

}

void
KtlLogContainerKernel::AsyncDeleteLogStreamContextKernel::StartDeleteLogStream(
    /* [in] */ const KtlLogStreamId& LogStreamId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _LogStreamId = LogStreamId;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogContainerKernel::AsyncDeleteLogStreamContextKernel::DeleteLogStreamAsync(
    /* [in] */ const KtlLogStreamId& LogStreamId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    _LogStreamId = LogStreamId;

    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);
    
    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogContainerKernel::AsyncDeleteLogStreamContextKernel::OnReuse(
    )
{
}

void
KtlLogContainerKernel::AsyncDeleteLogStreamContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetMarshaller()->GetRequestId());
    _BaseAsyncDeleteLogStream->Cancel();
}

KtlLogContainerKernel::AsyncDeleteLogStreamContextKernel::AsyncDeleteLogStreamContextKernel()
{
}

KtlLogContainerKernel::AsyncDeleteLogStreamContextKernel::~AsyncDeleteLogStreamContextKernel()
{
}

ktl::StatusCode
KtlLogContainerKernel::CreateAsyncDeleteLogStreamContext(
    /* [out] */ AsyncDeleteLogStreamContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogContainerKernel::AsyncDeleteLogStreamContextKernel::SPtr context;

    KInvariant(_BaseLogContainer != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncDeleteLogStreamContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogContainer.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogContainer = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}


//
// Open log stream
//
void
KtlLogContainerKernel::AsyncOpenLogStreamContextKernel::OnCompleted(
    )
{
#ifdef UPASSTHROUGH
    if (_IsOnActiveList)
    {
        bool b = _LogContainer->RemoveActiveContext(_ActiveContext);
        KInvariant(b);
    }
#endif

#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log container here so that destructor for
    // log container will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log container is cleaned up before
    // the request completes
    //
    _LogContainer = nullptr;
#endif
    _BaseAsyncOpenLogStream = nullptr;
}

void
KtlLogContainerKernel::AsyncOpenLogStreamContextKernel::LogStreamOpened(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    if (ktl::status::succeeded(status))
    {
        _LogStream->_BaseLogStream->AddKtlLogStream(*_LogStream);
        
        _LogStream->_LogStreamId = _LogStreamId;

        _LogStream->_WriteIC->SetReportFrequency(KInstrumentedComponent::DefaultReportFrequency);
        
        *_MaximumMetaDataLength = _LogStream->_BaseLogStream->QueryMaxMetadataLength();
        (*_ResultLogStreamPtr) = std::move(reinterpret_cast<KtlLogStream::SPtr&>(_LogStream));
    }

    _LogStream = nullptr;
    
    Complete(status);   
}

void
KtlLogContainerKernel::AsyncOpenLogStreamContextKernel::OnStart(
    )
{
    ktl::StatusCode status;
    
#ifdef UPASSTHROUGH
    _IsOnActiveList = false;
    status = _LogContainer->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
#endif
    
    _LogStream = _new(GetThisAllocationTag(), GetThisAllocator()) KtlLogStreamKernel(
                                                               *_LogContainer,
                                                               _LogContainer->_DiskId,
                                                               _LogContainer->_BaseLogContainer->QueryUserRecordSystemMetadataOverhead());
        
    if (!_LogStream)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    status = _LogStream->Status();
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }   

    status = _LogStream->_WriteIC->SetComponentName(L"KernelWrite", _LogStreamId.Get());
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }   
    
    OverlayLog::AsyncOpenLogStreamContext::SPtr asyncOpenLogStream;
    
    status = _LogContainer->_BaseLogContainer->CreateAsyncOpenLogStreamContext(asyncOpenLogStream);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    _BaseAsyncOpenLogStream = down_cast<OverlayLog::AsyncOpenLogStreamContextOverlay>(asyncOpenLogStream);
        
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogContainerKernel::AsyncOpenLogStreamContextKernel::LogStreamOpened);
    _BaseAsyncOpenLogStream->StartOpenLogStream(_LogStreamId,
                                                _LogStream->_BaseLogStream,
                                                this,
                                                completion);
}

void
KtlLogContainerKernel::AsyncOpenLogStreamContextKernel::StartOpenLogStream(
    /* [in] */ const KtlLogStreamId& LogStreamId,
    /* [out] */ std::uint32_t* MaximumMetaDataLength,
    /* [out] */ KtlLogStream::SPtr& LogStream,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _LogStreamId = LogStreamId;
    _MaximumMetaDataLength = MaximumMetaDataLength;
    _ResultLogStreamPtr = &LogStream;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogContainerKernel::AsyncOpenLogStreamContextKernel::OpenLogStreamAsync(
    /* [in] */ const KtlLogStreamId& LogStreamId,
    /* [out] */ std::uint32_t* MaximumMetaDataLength,
    /* [out] */ KtlLogStream::SPtr& LogStream,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    _LogStreamId = LogStreamId;
    _MaximumMetaDataLength = MaximumMetaDataLength;
    _ResultLogStreamPtr = &LogStream;

    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogContainerKernel::AsyncOpenLogStreamContextKernel::OnReuse(
    )
{
}

void
KtlLogContainerKernel::AsyncOpenLogStreamContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetMarshaller()->GetRequestId());
    _BaseAsyncOpenLogStream->Cancel();
}

KtlLogContainerKernel::AsyncOpenLogStreamContextKernel::AsyncOpenLogStreamContextKernel()
{
}

KtlLogContainerKernel::AsyncOpenLogStreamContextKernel::~AsyncOpenLogStreamContextKernel()
{
}

ktl::StatusCode
KtlLogContainerKernel::CreateAsyncOpenLogStreamContext(
    /* [out] */ AsyncOpenLogStreamContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogContainerKernel::AsyncOpenLogStreamContextKernel::SPtr context;

    KInvariant(_BaseLogContainer != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncOpenLogStreamContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogContainer.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogContainer = this;

    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

//
// Close
//
void
KtlLogContainerKernel::AsyncCloseContextKernel::OnCompleted(
    )
{
#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log container here so that destructor for
    // log container will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log container is cleaned up before
    // the request completes
    //
    _LogContainer = nullptr;
#endif
    
    _BaseAsyncCloseLog = nullptr;
    
#ifdef UPASSTHROUGH
    if (_CloseCallbackPtr)
    {
        _CloseCallbackPtr(_ParentAsyncContext,
            *up_cast<KtlLogContainer, KtlLogContainerKernel>(_LogContainer),
            Status());
    }
#endif
}

void
KtlLogContainerKernel::AsyncCloseContextKernel::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogContainerKernel::AsyncCloseContextKernel::OperationCompletion);

    KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(_LogContainer->_LogContainerId),
                        "KtlLogContainerKernel::AsyncCloseContextKernel", Status,
                        _State, (std::uint64_t)this, 0, 0);
    
    
    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        _State = CompletedWithError;
        Complete(Status);
        return;
    }
    
    switch (_State)
    {
        case Initial:
        {
            _State = StartOperationDrain;

            //
            // Take lock here to ensure that no new requests get added to the
            // container after marking the container as closed
            //
            K_LOCK_BLOCK(_LogContainer->_ThisLock)
            {
                if (_LogContainer->_IsClosed)
                {
                    //
                    // Since this shim object was already closed there
                    // is nothing to do
                    //
                    _State = Completed;
#if UPASSTHROUGH
                    KTraceFailedAsyncRequest(STATUS_OBJECT_NO_LONGER_EXISTS, this, 0, 0);
                    Complete(STATUS_OBJECT_NO_LONGER_EXISTS);
#else
                    Complete(STATUS_SUCCESS);
#endif
                    return;
                }
                
                //
                // Indicate that the stream is closed and no new requests should be
                // added
                //
                _LogContainer->_IsClosed = true;

                //
                // Set flag so that when list is empty the event is signalled.
                // Functionality for Close is to wait for all operations to be
                // drained.
                //
                _LogContainer->_ContextList.SignalWhenEmpty();
            }

#if 0
            if (_Abort)
            {
                // TODO: abort all other requests
            }
#endif
            _WaitContext->StartWaitUntilSet(this,
                                            completion);
            
            break;
        }

        case StartOperationDrain:
        {
            //
            // Now close overlay log downstream
            //
            _State = CloseOverlayLog;

            Status = _LogContainer->_BaseLogContainer->GetOverlayManager()->CreateAsyncCloseLogContext(_BaseAsyncCloseLog);
            if (!ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);                
                _State = CompletedWithError;
                Complete(Status);
                return;
            }

            _BaseAsyncCloseLog->StartCloseLog(_LogContainer->_BaseLogContainer,
                                              this,
                                              completion);
            
            break;
        }

        case CloseOverlayLog:
        {
            Complete(STATUS_SUCCESS);
            break;
        }

        
        default:
        {
            KInvariant(false);
            
            KTraceFailedAsyncRequest(Status, this, _State, 0);
            
            _State = CompletedWithError;
            Complete(STATUS_UNSUCCESSFUL);
            return;
        }
    }    
}

#ifdef UPASSTHROUGH
void
KtlLogContainerKernel::AsyncCloseContextKernel::StartClose(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
    )
{
    _State = Initial;
    _CloseCallbackPtr = CloseCallbackPtr;
    _ParentAsyncContext = ParentAsyncContext;
    Start(ParentAsyncContext, nullptr); 
}
#endif

void
KtlLogContainerKernel::AsyncCloseContextKernel::StartClose(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _State = Initial;
    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogContainerKernel::AsyncCloseContextKernel::CloseAsync(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    _State = Initial;
    
    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogContainerKernel::AsyncCloseContextKernel::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    FSMContinue(status); 
}

void
KtlLogContainerKernel::AsyncCloseContextKernel::OnStart(
    )
{
    KInvariant(_State == Initial);

    FSMContinue(STATUS_SUCCESS);   
}

void
KtlLogContainerKernel::AsyncCloseContextKernel::OnReuse(
    )
{
    _WaitContext->Reuse();
}

void
KtlLogContainerKernel::AsyncCloseContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

KtlLogContainerKernel::AsyncCloseContextKernel::AsyncCloseContextKernel()
{
#ifdef UPASSTHROUGH
    _CloseCallbackPtr = NULL;
    _ParentAsyncContext = NULL;
#endif
}

KtlLogContainerKernel::AsyncCloseContextKernel::~AsyncCloseContextKernel()
{
}

ktl::StatusCode
KtlLogContainerKernel::CreateAsyncCloseContext(
    /* [out] */ AsyncCloseContextKernel::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogContainerKernel::AsyncCloseContextKernel::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncCloseContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogContainer.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    status = _ContextList.CreateWaitContext(GetThisAllocator(),
                                            GetThisAllocationTag(),
                                            context->_WaitContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = std::move(context);
    
    return(STATUS_SUCCESS); 
}

ktl::StatusCode
KtlLogContainerKernel::StartClose(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
)
{
#ifdef UPASSTHROUGH
    ktl::StatusCode status;
    KtlLogContainerKernel::AsyncCloseContextKernel::SPtr closeContext;

    status = CreateAsyncCloseContext(closeContext);
    if (ktl::status::succeeded(status))
    {
        closeContext->_LogContainer = this;
        closeContext->StartClose(ParentAsyncContext,
                                 CloseCallbackPtr);
    }
    
    return(status);
#endif
#if defined(UDRIVER) || defined(KDRIVER)    
    static_cast<void>(ParentAsyncContext);
    static_cast<void>(CloseCallbackPtr);
    
    KInvariant(false);

    return(STATUS_SUCCESS);
#endif
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogContainerKernel::CloseAsync(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    ktl::StatusCode status;
    KtlLogContainerKernel::AsyncCloseContextKernel::SPtr closeContext;

    status = CreateAsyncCloseContext(closeContext);
    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }
    
    closeContext->_LogContainer = this;

    co_return co_await closeContext->CloseAsync(ParentAsyncContext);
}
#endif

void
KtlLogContainerKernel::AsyncAssignAliasContextKernel::OnCompleted(
    )
{
#ifdef UPASSTHROUGH
    if (_IsOnActiveList)
    {
        bool b = _LogContainer->RemoveActiveContext(_ActiveContext);
        KInvariant(b);
    }
#endif

#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log container here so that destructor for
    // log container will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log container is cleaned up before
    // the request completes
    //
    _LogContainer = nullptr;
#endif
    _Alias = nullptr;
}

void
KtlLogContainerKernel::AsyncAssignAliasContextKernel::AliasAssigned(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }   

    Complete(status);   
}

void
KtlLogContainerKernel::AsyncAssignAliasContextKernel::OnStart(
    )
{
    ktl::StatusCode status;

#ifdef UPASSTHROUGH
    _IsOnActiveList = false;
    status = _LogContainer->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
#endif
    
    if (_Alias->Length() > KtlLogContainer::MaxAliasLength)
    {
        status = STATUS_NAME_TOO_LONG;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    //
    // Now persist the aliases on disk
    //
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogContainerKernel::AsyncAssignAliasContextKernel::AliasAssigned); 
    _AsyncAliasOperation->StartUpdateAlias(*_Alias,
                                           _LogStreamId,
                                           this,
                                           completion);
}

void
KtlLogContainerKernel::AsyncAssignAliasContextKernel::StartAssignAlias(
    /* [in] */ KString::CSPtr& Alias,
    /* [in] */ KtlLogStreamId LogStreamId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    
    _LogStreamId = LogStreamId;
    _Alias = Alias;
    
    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogContainerKernel::AsyncAssignAliasContextKernel::AssignAliasAsync(
    /* [in] */ KString::CSPtr& Alias,
    /* [in] */ KtlLogStreamId LogStreamId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{    
    _LogStreamId = LogStreamId;
    _Alias = Alias;

    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogContainerKernel::AsyncAssignAliasContextKernel::OnReuse(
    )
{
    _AsyncAliasOperation->Reuse();
}

void
KtlLogContainerKernel::AsyncAssignAliasContextKernel::OnCancel(
    )
{
    //
    // AssignAlias is invoked as a subop from CreateLogStream. In that
    // case the marshaller is not set
    //
    KTraceCancelCalled(this, false, false, _ActiveContext.GetMarshaller() ? _ActiveContext.GetMarshaller()->GetRequestId() : 0);
    _AsyncAliasOperation->Cancel();
}

KtlLogContainerKernel::AsyncAssignAliasContextKernel::AsyncAssignAliasContextKernel()
{
}

KtlLogContainerKernel::AsyncAssignAliasContextKernel::~AsyncAssignAliasContextKernel()
{
}

ktl::StatusCode
KtlLogContainerKernel::CreateAsyncAssignAliasContext(
    /* [out] */ AsyncAssignAliasContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogContainerKernel::AsyncAssignAliasContextKernel::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncAssignAliasContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, NULL, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    status = _BaseLogContainer->CreateAsyncAliasOperationContext(context->_AsyncAliasOperation);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
            
    context->_LogContainer = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}


//
// Remove alias
//
void
KtlLogContainerKernel::AsyncRemoveAliasContextKernel::OnCompleted(
    )
{
#ifdef UPASSTHROUGH
    if (_IsOnActiveList)
    {
        bool b = _LogContainer->RemoveActiveContext(_ActiveContext);
        KInvariant(b);
    }
#endif
    
#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log container here so that destructor for
    // log container will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log container is cleaned up before
    // the request completes
    //
    _LogContainer = nullptr;
#endif
    _Alias = nullptr;
}

void
KtlLogContainerKernel::AsyncRemoveAliasContextKernel::AliasRemoved(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }   

    Complete(status);   
}

void
KtlLogContainerKernel::AsyncRemoveAliasContextKernel::OnStart(
    )
{
    //
    // Remove the alias
    //
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogContainerKernel::AsyncRemoveAliasContextKernel::AliasRemoved);
    
#ifdef UPASSTHROUGH
    _IsOnActiveList = false;
    ktl::StatusCode status = _LogContainer->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
#endif

    _AsyncAliasOperation->StartRemoveAlias(*_Alias,
                                           this,
                                           completion);
}

void
KtlLogContainerKernel::AsyncRemoveAliasContextKernel::StartRemoveAlias(
    /* [in] */ KString::CSPtr& Alias,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _Alias = Alias;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogContainerKernel::AsyncRemoveAliasContextKernel::RemoveAliasAsync(
    /* [in] */ KString::CSPtr& Alias,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{    
    _Alias = Alias;

    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogContainerKernel::AsyncRemoveAliasContextKernel::OnReuse(
    )
{
    _AsyncAliasOperation->Reuse();
}

void
KtlLogContainerKernel::AsyncRemoveAliasContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetMarshaller()->GetRequestId());
    _AsyncAliasOperation->Cancel();
}

KtlLogContainerKernel::AsyncRemoveAliasContextKernel::AsyncRemoveAliasContextKernel()
{
}

KtlLogContainerKernel::AsyncRemoveAliasContextKernel::~AsyncRemoveAliasContextKernel()
{
}

ktl::StatusCode
KtlLogContainerKernel::CreateAsyncRemoveAliasContext(
    /* [out] */ AsyncRemoveAliasContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogContainerKernel::AsyncRemoveAliasContextKernel::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncRemoveAliasContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, NULL, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    status = _BaseLogContainer->CreateAsyncAliasOperationContext(context->_AsyncAliasOperation);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
                            
    context->_LogContainer = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

//
// Resolve alias
//
void
KtlLogContainerKernel::AsyncResolveAliasContextKernel::OnCompleted(
    )
{
#ifdef UPASSTHROUGH
    if (_IsOnActiveList)
    {
        bool b = _LogContainer->RemoveActiveContext(_ActiveContext);
        KInvariant(b);
    }
#endif

#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log container here so that destructor for
    // log container will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log container is cleaned up before
    // the request completes
    //
    _LogContainer = nullptr;
#endif
    _Alias = nullptr;
}

void
KtlLogContainerKernel::AsyncResolveAliasContextKernel::OnStart(
    )
{
    ktl::StatusCode status;

#ifdef UPASSTHROUGH
    _IsOnActiveList = false;
    status = _LogContainer->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
#endif  
    
    status = _LogContainer->_BaseLogContainer->LookupAlias(*_Alias, *_LogStreamId);
    if (! ktl::status::succeeded(status))
    {
        if (status == STATUS_NOT_FOUND)
        {
            KDbgCheckpointWDataInformational(0,
                                "AsyncResolveAlias", status, (std::uint64_t)this, 0, 0, 0);
        } else {
            KTraceFailedAsyncRequest(status, this, 0, 0);
        }
    }
    
    Complete(status);
}

void
KtlLogContainerKernel::AsyncResolveAliasContextKernel::StartResolveAlias(
    /* [in] */ KString::CSPtr& Alias,
    /* [out] */ KtlLogStreamId* LogStreamId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _Alias = Alias;
    _LogStreamId = LogStreamId;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogContainerKernel::AsyncResolveAliasContextKernel::ResolveAliasAsync(
    /* [in] */ KString::CSPtr & Alias,
    /* [out] */ KtlLogStreamId* LogStreamId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{    
    _Alias = Alias;
    _LogStreamId = LogStreamId;

    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogContainerKernel::AsyncResolveAliasContextKernel::OnReuse(
    )
{
}

void
KtlLogContainerKernel::AsyncResolveAliasContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetMarshaller()->GetRequestId());
}

KtlLogContainerKernel::AsyncResolveAliasContextKernel::AsyncResolveAliasContextKernel()
{
}

KtlLogContainerKernel::AsyncResolveAliasContextKernel::~AsyncResolveAliasContextKernel()
{
}

ktl::StatusCode
KtlLogContainerKernel::CreateAsyncResolveAliasContext(
    /* [out] */ AsyncResolveAliasContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogContainerKernel::AsyncResolveAliasContextKernel::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncResolveAliasContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, NULL, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogContainer = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

//
// EnumerateStreams
//
void
KtlLogContainerKernel::AsyncEnumerateStreamsContextKernel::OnCompleted(
    )
{
#ifdef UPASSTHROUGH
    if (_IsOnActiveList)
    {
        bool b = _LogContainer->RemoveActiveContext(_ActiveContext);
        KInvariant(b);
    }
#endif
    
#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log container here so that destructor for
    // log container will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log container is cleaned up before
    // the request completes
    //
    _LogContainer = nullptr;
#endif
}

void KtlLogContainerKernel::AsyncEnumerateStreamsContextKernel::Completion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }   

    Complete(status);   
}

void
KtlLogContainerKernel::AsyncEnumerateStreamsContextKernel::OnStart(
    )
{
    ktl::StatusCode status;

#ifdef UPASSTHROUGH
    _IsOnActiveList = false;
    status = _LogContainer->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
#endif
    
    OverlayLog::AsyncEnumerateStreamsContextOverlay::SPtr asyncEnumerateStreamsContext;

    status = _LogContainer->_BaseLogContainer->CreateAsyncEnumerateStreamsContext(asyncEnumerateStreamsContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);               
        return;
    }

    KAsyncContextBase::CompletionCallback completion(this, &KtlLogContainerKernel::AsyncEnumerateStreamsContextKernel::Completion); 
    asyncEnumerateStreamsContext->StartEnumerateStreams(*_LogStreamIds,
                                                        this,
                                                        completion);    
}

void
KtlLogContainerKernel::AsyncEnumerateStreamsContextKernel::StartEnumerateStreams(
    /* [out] */ KArray<KtlLogStreamId>& LogStreamIds,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _LogStreamIds = &LogStreamIds;
    
    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogContainerKernel::AsyncEnumerateStreamsContextKernel::EnumerateStreamsAsync(
    /* [out] */ KArray<KtlLogStreamId>& LogStreamIds,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    _LogStreamIds = &LogStreamIds;

    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogContainerKernel::AsyncEnumerateStreamsContextKernel::OnReuse(
    )
{
}

void
KtlLogContainerKernel::AsyncEnumerateStreamsContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetMarshaller()->GetRequestId());
}

KtlLogContainerKernel::AsyncEnumerateStreamsContextKernel::AsyncEnumerateStreamsContextKernel()
{
}

KtlLogContainerKernel::AsyncEnumerateStreamsContextKernel::~AsyncEnumerateStreamsContextKernel()
{
}

ktl::StatusCode
KtlLogContainerKernel::CreateAsyncEnumerateStreamsContext(
    /* [out] */ AsyncEnumerateStreamsContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogContainerKernel::AsyncEnumerateStreamsContextKernel::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncEnumerateStreamsContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, NULL, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogContainer = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}
