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
#include <kinternal.h>
#else
static void KtlAttachThread() {}
#endif

import opensf.os.process;

KThread::KThread(StartRoutine start, void* parameter)
{
    try
    {
        _thread = std::thread([start, parameter]
        {
            KtlAttachThread();
            start(parameter);
        });
    }
    catch (std::system_error const&)
    {
        SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES);
    }
    catch (std::bad_alloc const&)
    {
        SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES);
    }
}

KThread::~KThread()
{
    Wait();
}

void KThread::Wait()
{
    std::call_once(_joined, [this] { if (_thread.joinable()) { _thread.join(); } });
}

KThread::Id KThread::GetCurrentThreadId()
{
    return opensf::os::thread_id();
}

const KThread::Id KThread::InvalidThreadId = MAXULONGLONG;

BOOLEAN KThread::SetThreadPriority(Priority priority)
{
#if defined(PLATFORM_UNIX)
    UNREFERENCED_PARAMETER(priority);
    return FALSE;
#else
    return ::SetThreadPriority(_thread.native_handle(), priority) != FALSE;
#endif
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
