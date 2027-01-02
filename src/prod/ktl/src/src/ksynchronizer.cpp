/*++

Copyright (c) 2012  Microsoft Corporation

Module Name:

    ksynchronizer.cpp

Abstract:

    This file implements the KSynchronizer class.

Author:

    Peng Li (pengli)    12-March-2012

Environment:

    Kernel Mode or User Mode

Notes:

Revision History:

--*/

module opensf.ktl.async;
import std;

    
KSynchronizer::KSynchronizer(
    /* [in] */ bool IsManualReset
    ) : 
    _Event(
        IsManualReset,      // IsManualReset
        false               // InitialState
        ),
    _CompletionStatus(ktl::status::success)
{
    _Callback.Bind(this, &KSynchronizer::AsyncCompletion);
    SetConstructorStatus(_Event.Status());
}

KSynchronizer::~KSynchronizer() 
{
}

KAsyncContextBase::CompletionCallback
KSynchronizer::AsyncCompletionCallback()
{
    return _Callback;
}    

KSynchronizer::operator KAsyncContextBase::CompletionCallback()
{
    return _Callback;
}    

ktl::StatusCode
KSynchronizer::WaitForCompletion(
    /* [in][optional] */ std::uint32_t TimeoutInMilliseconds,
    /* [out][optional] */ bool* IsCompleted
    )
{
    bool const completed = _Event.WaitUntilSet(TimeoutInMilliseconds);
    if (IsCompleted) { *IsCompleted = completed; }
    return completed ? _CompletionStatus : ktl::status::io_timeout;
}

void KSynchronizer::Reset()
{
    _Event.ResetEvent();
    _CompletionStatus = ktl::status::success;
}

void
KSynchronizer::OnCompletion(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KAsyncContextBase& CompletingOperation
    )
{
    static_cast<void>(Parent);
    static_cast<void>(CompletingOperation);
}

void
KSynchronizer::AsyncCompletion(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KAsyncContextBase& CompletingOperation
    )
{
    _CompletionStatus = CompletingOperation.Status();
    OnCompletion(Parent, CompletingOperation);
    
    _Event.SetEvent();
}    

