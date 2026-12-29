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

#include <ktl.h>
    
KSynchronizer::KSynchronizer(
    std::uint8_t IsManualReset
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
    std::uint32_t TimeoutInMilliseconds,
    std::uint8_t* IsCompleted
    )
{
    std::uint8_t b = _Event.WaitUntilSet(TimeoutInMilliseconds);
    if (!b)
    {
        if (IsCompleted)
        {
            *IsCompleted = false;
        }
        
        return ktl::status::io_timeout;
    }
    else
    {        
        if (IsCompleted)
        {
            *IsCompleted = true;
        }
        
        return _CompletionStatus;
    }
}

void KSynchronizer::Reset()
{
    _Event.ResetEvent();
    _CompletionStatus = ktl::status::success;
}

void
KSynchronizer::OnCompletion(
    KAsyncContextBase* const Parent,
    KAsyncContextBase& CompletingOperation
    )
{
    static_cast<void>(Parent);
    static_cast<void>(CompletingOperation);
}

void
KSynchronizer::AsyncCompletion(
    KAsyncContextBase* const Parent,
    KAsyncContextBase& CompletingOperation
    )
{
    _CompletionStatus = CompletingOperation.Status();
    OnCompletion(Parent, CompletingOperation);
    
    _Event.SetEvent();
}    

