/*++

Module Name:

    kthread.cpp

Abstract:

    This file contains the user mode implementation of a KThread object.

Author:

    Norbert P. Kusters (norbertk) 28-Sep-2010

Environment:

    User mode

Notes:

Revision History:

--*/

#include <ktl.h>
#if defined(PLATFORM_UNIX)
#include <signal.h>
#include <unistd.h>
#define NULL 0
#endif


KThread::~KThread()
{
    Cleanup();
}

KThread::KThread(
    __in StartRoutine StartRoutine,
    __inout_opt VOID* Parameter
    )
{
    Zero();
    SetConstructorStatus(Initialize(StartRoutine, Parameter));
}

NTSTATUS
KThread::Create(
    __in StartRoutine StartRoutine,
    __inout VOID* Parameter,
    __out KThread::SPtr& Thread,
    __in KAllocator& Allocator,
    __in ULONG AllocationTag
    )

/*++

Routine Description:

    This routine creates a new thread with the given start routine and returns a smart pointer to it.

Arguments:

    StartRoutine    - Supplies the start routine.

    Parameter       - Supplies the parameter.

    Thread          - Returns a smart pointer to the newly created thread.

    AllocationTag   - Supplies the allocation tag.

Return Value:

    NTSTATUS

--*/

{
    KThread* thread;
    NTSTATUS status;

    thread = _new(AllocationTag, Allocator) KThread(StartRoutine, Parameter);

    if (!thread) {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    status = thread->Status();

    if (!NT_SUCCESS(status)) {
        _delete(thread);
        return status;
    }

    Thread = thread;

    return STATUS_SUCCESS;
}

VOID
KThread::Wait(
    )

/*++

Routine Description:

    This routine will wait until the thread exits.

Arguments:

    None.

Return Value:

    None.

--*/

{

    #if !defined(PLATFORM_UNIX)
    WaitForSingleObject(_ThreadHandle, INFINITE);
    #else
    VOID WaitThread(HANDLE hThread);
    WaitThread(_ThreadHandle);
    #endif

    _WaitPerformed = TRUE;
}

VOID
KThread::Zero(
    )

/*++

Routine Description:

    This routine initializes the KThread object.

Arguments:

    None.

Return Value:

    None.

--*/

{
    _ThreadHandle = NULL;
    _StartRoutine = NULL;
    _Parameter = NULL;
    _WaitPerformed = FALSE;

}

VOID
KThread::Cleanup(
    )

/*++

Routine Description:

    This routine runs down the given thread, holding this thread hostage until it exits.

Arguments:

    None.

Return Value:

    None.

--*/

{
    if (!_ThreadHandle) {
        return;
    }

    if (!_WaitPerformed) {
        Wait();
    }

    CloseHandle(_ThreadHandle);

}


DWORD
KThread::HostStartRoutine(
    __inout VOID* Thread
    )

/*++

Routine Description:

    This routine is the proxy start routine for this thread object.

Arguments:

    Thread  - Supplies a pointer to the thread object.

Return Value:

    None.

--*/

{
    KThread* thread = (KThread*) Thread;

    thread->_StartRoutine(thread->_Parameter);

    return 0;
}


NTSTATUS
KThread::Initialize(
    __in StartRoutine StartRoutine,
    __inout VOID* Parameter
    )

/*++

Routine Description:

    This routine initializes a new KThread object.

Arguments:

    StartRoutine    - Supplies the start routine.

    Parameter       - Supplies the parameter.

Return Value:

    NTSTATUS

--*/

{
    _StartRoutine = StartRoutine;
    _Parameter = Parameter;

    _ThreadHandle = CreateThread(NULL, 0, KThread::HostStartRoutine, this, 0, NULL);

    if (!_ThreadHandle) {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    return STATUS_SUCCESS;
}


KThread::Id
KThread::GetCurrentThreadId()
//
//  Return the calling thread's unique ThreadId
//
{
        return static_cast<KThread::Id>(::GetCurrentThreadId());
}

const KThread::Id
KThread::InvalidThreadId = MAXULONGLONG;

BOOLEAN
KThread::SetThreadPriority(
    __in KThread::Priority Priority
    )
{
    BOOL b = ::SetThreadPriority(_ThreadHandle, Priority);
    return b ? TRUE : FALSE;
}
