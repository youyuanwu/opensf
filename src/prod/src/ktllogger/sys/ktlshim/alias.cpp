// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#ifdef UNIFY
#define UPASSTHROUGH 1
#endif

#include "KtlLogShimKernel.h"

import std;

AliasToStreamEntry::AliasToStreamEntry(
    /* [in] */ KtlLogStreamId& LogStreamId
    ) : _StreamId(LogStreamId)
{
}

AliasToStreamEntry::~AliasToStreamEntry()
{
}

ContainerAliasToStreamTable::ContainerAliasToStreamTable(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
    ) :
        GlobalTable<AliasToStreamEntry, KString::CSPtr>(Allocator, AllocationTag)
{
}

ContainerAliasToStreamTable::~ContainerAliasToStreamTable()
{
    Clear();
}

void
ContainerAliasToStreamTable::Clear()
{
    ktl::StatusCode status = STATUS_SUCCESS;
    AliasToStreamEntry::SPtr aliasEntry;
    KString::CSPtr alias;
    
    K_LOCK_BLOCK(GetLock())
    {
        while (ktl::status::succeeded(status))
        {
            void* index;
            
            status = GetFirstObjectNoLock(aliasEntry, alias, index);
            if (ktl::status::succeeded(status))
            {
                RemoveObjectNoLock(aliasEntry, alias);
            }
        }
    }
}

StreamToAliasEntry::StreamToAliasEntry(
    /* [in] */ KString const & Alias
    ) : _Alias(&Alias)
{
}

StreamToAliasEntry::~StreamToAliasEntry()
{
}

ContainerStreamToAliasTable::ContainerStreamToAliasTable(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
    ) :
        GlobalTable<StreamToAliasEntry, KtlLogStreamId>(Allocator, AllocationTag)
{
}

ContainerStreamToAliasTable::~ContainerStreamToAliasTable()
{
    Clear();
}

void
ContainerStreamToAliasTable::Clear()
{
    ktl::StatusCode status = STATUS_SUCCESS;
    StreamToAliasEntry::SPtr aliasEntry;
    KtlLogStreamId streamId;
    
    K_LOCK_BLOCK(GetLock())
    {
        while (ktl::status::succeeded(status))
        {
            void* index;
            
            status = GetFirstObjectNoLock(aliasEntry, streamId, index);
            if (ktl::status::succeeded(status))
            {
                RemoveObjectNoLock(aliasEntry, streamId);
            }
        }
    }
}


ktl::StatusCode
OverlayLog::LookupAlias(
    /* [in] */ KString const & Alias,
    /* [out] */ KtlLogStreamId& LogStreamId
    )
{
    ktl::StatusCode status = STATUS_SUCCESS;
    AliasToStreamEntry::SPtr aliasEntry;
    KString::CSPtr alias = &Alias;

    K_LOCK_BLOCK(_AliasTablesLock)
    {
        status = _AliasToStreamTable.LookupObjectNoLock(aliasEntry,
                                                        alias);
        if (ktl::status::succeeded(status))
        {
            LogStreamId = aliasEntry->GetStreamId();
        }
    }
    
    return(status);
}

ktl::StatusCode
OverlayLog::AddOrUpdateAlias(
    /* [in] */ KString const & Alias,
    /* [in] */ KtlLogStreamId& LogStreamId
    )
{
    ktl::StatusCode status;
    AliasToStreamEntry::SPtr aliasToStreamEntry;
    StreamToAliasEntry::SPtr streamToAliasEntry;
    KString::CSPtr alias = &Alias;

    aliasToStreamEntry = _new(GetThisAllocationTag(), GetThisAllocator()) AliasToStreamEntry(LogStreamId);
    if (! aliasToStreamEntry)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, NULL, 0, 0);      
        return(status);
    }

    status = aliasToStreamEntry->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    streamToAliasEntry = _new(GetThisAllocationTag(), GetThisAllocator()) StreamToAliasEntry(Alias);
    if (! streamToAliasEntry)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, NULL, 0, 0);      
        return(status);
    }

    status = streamToAliasEntry->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    //
    // Clean the alias in case it previously pointed to another stream
    //
    K_LOCK_BLOCK(_AliasTablesLock)
    {
        KtlLogStreamId logStreamId;
        RemoveAliasByAliasNoLock(*alias, logStreamId);

        status = _AliasToStreamTable.AddOrUpdateObjectNoLock(aliasToStreamEntry,
                                                             alias);
        if (ktl::status::succeeded(status))
        {
            status = _StreamToAliasTable.AddOrUpdateObjectNoLock(streamToAliasEntry,
                                                                 LogStreamId);
        }
    }
        
    return(status); 
}

ktl::StatusCode
OverlayLog::RemoveAliasByAliasNoLock(
    /* [in] */ KString const & Alias,
    /* [out] */ KtlLogStreamId& StreamId
    )
{
    ktl::StatusCode status = STATUS_SUCCESS;
    AliasToStreamEntry::SPtr aliasToStreamEntry;
    StreamToAliasEntry::SPtr streamToAliasEntry;
    KString::CSPtr alias = &Alias;

	//
	// First remove alias from the alias to stream table
	//
	status = _AliasToStreamTable.RemoveObjectNoLock(aliasToStreamEntry,
													alias);

	if (! ktl::status::succeeded(status))
	{
		return(status);
	}

	//
	// Grab the stream id from the entry
	//
	StreamId = aliasToStreamEntry->GetStreamId();

	//
	// Next remove streamid from the stream to alias table
	//
	status = _StreamToAliasTable.RemoveObjectNoLock(streamToAliasEntry,
													StreamId);
    
    return(status); 
}

ktl::StatusCode
OverlayLog::RemoveAliasByAlias(
    /* [in] */ KString const & Alias,
    /* [out] */ KtlLogStreamId& StreamId
    )
{
    ktl::StatusCode status = STATUS_SUCCESS;

    K_LOCK_BLOCK(_AliasTablesLock)
    {
		status = RemoveAliasByAliasNoLock(Alias, StreamId);
    }
    
    return(status); 
}

ktl::StatusCode
OverlayLog::RemoveAliasByStreamId(
    /* [in] */ KtlLogStreamId& StreamId
    )
{
    ktl::StatusCode status = STATUS_SUCCESS;
    AliasToStreamEntry::SPtr aliasToStreamEntry;
    StreamToAliasEntry::SPtr streamToAliasEntry;
    KString::CSPtr alias;

    K_LOCK_BLOCK(_AliasTablesLock)
    {
        //
        // First remove alias from the stream to alias table
        //
        status = _StreamToAliasTable.RemoveObjectNoLock(streamToAliasEntry,
                                                        StreamId);

        if (! ktl::status::succeeded(status))
        {
            return(status);
        }

        //
        // Grab the stream id from the entry
        //
        alias = streamToAliasEntry->GetAlias();

        //
        // Next remove alias to stream table
        //
        status = _AliasToStreamTable.RemoveObjectNoLock(aliasToStreamEntry,
                                                        alias);
    }

    return(status); 
}


void
OverlayLog::AliasOperationContext::OnCompleted(
    )
{
    _Alias = nullptr;
}

void OverlayLog::AliasOperationContext::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayLog::AliasOperationContext::OperationCompletion);
    KStringView const emptyAlias(L"");
    KStringView const * alias = NULL;

    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        _State = CompletedWithError;
        Complete(Status);
        return;
    }
    
    switch (_State)
    {
        case InitialRemove:
        {
            //
            // Remove alias from the in memory table
            //
            Status = _OverlayLog->RemoveAliasByAlias(*_Alias,
                                                     _StreamId);
            
            
            if (! ktl::status::succeeded(Status))
            {
                //
                // Alias not found
                //
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                _State = CompletedWithError;
                Complete(Status);               
                return;
            }

            //
            // Removing alias means updating the alias value to empty
            //
            alias = &emptyAlias;
            
            // Fall through
        }

        case InitialAdd:
        {
            OverlayStreamFreeService::SPtr osfs;
            std::uint32_t entryIndex;

            //
            // Find the entry in the shared metadata so it can be
            // updated for both the add and remove cases
            //
            Status = _OverlayLog->_StreamsTable.FindOverlayStream(_StreamId,
                                                                  osfs);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                _State = CompletedWithError;
                Complete(Status);
                return;
            }

            entryIndex = osfs->GetLCMBEntryIndex();

            bool freed = _OverlayLog->_StreamsTable.ReleaseOverlayStream(*osfs);
            KInvariant( ! freed);       
            
            if (_State == InitialAdd)
            {
                //
                // Clean any other aliases pointing to our stream id
                //
                Status = _OverlayLog->RemoveAliasByStreamId(_StreamId);


                if (! ktl::status::succeeded(Status))
                {
                    //
                    // StreamId not found
                    //
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                }
                
                //
                // Add alias to in memory table
                //
                Status = _OverlayLog->AddOrUpdateAlias(*_Alias,
                                                       _StreamId);
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    _State = CompletedWithError;
                    Complete(Status);               
                    return;
                }
                
                alias = _Alias.RawPtr();
            }
            
            _State = UpdateAliasEntry;
                                    
            _UpdateLCMBEntry->StartUpdateEntry(_StreamId,
                                               NULL,                     // No change to container path
                                               alias,          // TODO: Pass KString ??
                                               (SharedLCMBInfoAccess::DispositionFlags)-1,
                                               false,                    // Do not remove alias
                                               entryIndex,              
                                               this,
                                               completion);                                            
            
            break;
        }

        case UpdateAliasEntry:
        {
            Complete(STATUS_SUCCESS);
            break;
        }
        
        default:
        {
            KInvariant(false);
        }
    }    
}

void OverlayLog::AliasOperationContext::StartUpdateAlias(
    /* [in] */ KString const & Alias,
    /* [in] */ KtlLogStreamId LogStreamId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    KInvariant(_State == Unassigned);
    
    _State = InitialAdd;
    _Alias = &Alias;
    _StreamId = LogStreamId;

    Start(ParentAsyncContext, CallbackPtr);
}

void OverlayLog::AliasOperationContext::StartRemoveAlias(
    /* [in] */ KString const & Alias,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    KInvariant(_State == Unassigned);

    _State = InitialRemove;
    _Alias = &Alias;

    Start(ParentAsyncContext, CallbackPtr);
}

void
OverlayLog::AliasOperationContext::OnStart(
    )
{
    KInvariant((_State == InitialAdd) || (_State == InitialRemove));

    FSMContinue(STATUS_SUCCESS);   
}

void OverlayLog::AliasOperationContext::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    FSMContinue(status); 
}
                
                
void
OverlayLog::AliasOperationContext::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

void
OverlayLog::AliasOperationContext::OnReuse(
    )
{
    _State = Unassigned;
	_UpdateLCMBEntry->Reuse();
}

OverlayLog::AliasOperationContext::AliasOperationContext(
    /* [in] */ OverlayLog& OC
    ) : _OverlayLog(&OC),
        _State(Unassigned)
{
    ktl::StatusCode status;
    
    status = _OverlayLog->_LCMBInfo->CreateAsyncUpdateEntryContext(_UpdateLCMBEntry);
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
    }
}

OverlayLog::AliasOperationContext::~AliasOperationContext()
{
}


ktl::StatusCode
OverlayLog::CreateAsyncAliasOperationContext(
    /* [out] */ OverlayLog::AliasOperationContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    OverlayLog::AliasOperationContext::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AliasOperationContext(*this);
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, NULL, 0, 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = std::move(context);
    
    return(STATUS_SUCCESS); 
}
