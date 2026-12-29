/*++

Module Name:

    KNt.cpp

Abstract:

    This file contains the user mode implementation of the KNt routines.

Author:

    Norbert P. Kusters (norbertk) 17-Nov-2010

Environment:

    User mode

Notes:

Revision History:

--*/

#include "KtlTime.h"
#include <thread>
#include <ktl.h>

ULONG KNt::GetPageSize()
{
    static const auto pageSize = []
    {
        auto size = sysconf(_SC_PAGESIZE);
        KInvariant(size > 0);
        return static_cast<ULONG>(size);
    }();
    return pageSize;
}

ULONGLONG
KNt::GetTickCount64(
    )

/*++

Routine Description:

    This routine returns number of milliseconds that have elapsed since the system was started.

Arguments:

    None.

Return Value:

    The number of milliseconds that have elapsed since the system was started.

--*/

{
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}


LONGLONG
KNt::GetSystemTime(
    )

/*++

Routine Description:

    This routine returns the number of 100-nanosecond intervals since January 1, 1601 (UTC).

Arguments:

    None.

Return Value:

    The number of 100-nanosecond intervals since January 1, 1601 (UTC).

--*/

{
    auto now = std::chrono::floor<ktl::time::ticks>(std::chrono::system_clock::now());
    return (now - ktl::time::epoch).count();
}

LONGLONG
KNt::GetPerformanceTime(
    )

/*++

Routine Description:

    This routine returns a monotonic timestamp in 100 ns ticks.

Arguments:

    None.

Return Value:

    Performance counter

--*/

{
    using namespace std::chrono;
    return duration_cast<ktl::time::ticks>(steady_clock::now().time_since_epoch()).count();
}


VOID
KNt::Sleep(
    __in ULONG Milliseconds
    )
/*++
 *
 * Routine Description:
 *      This routine causes the thread to sleep for the specified number of
 *      milliseconds. Windows waits are alertable and may return early.
 *
 * Arguments:
 *      Milliseconds - Specifies the number of milliseconds to wait.
 *
 * Return Value:
 *      None
 *
 * Note:
 *      This routine should not be called by threads that are part of the RVD thread
 *      pool.
 *
-*/

{

    if (Milliseconds == 0) { std::this_thread::yield(); }
    else { std::this_thread::sleep_for(std::chrono::milliseconds(Milliseconds)); }

}
