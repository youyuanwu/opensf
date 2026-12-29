/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    ksemaphore.h

Abstract:

    This file defines a semaphore class.  This class can be compiled for user mode also.

Author:

    Norbert P. Kusters (norbertk) 28-Sep-2010

Environment:

    User mode

Notes:

--*/

#pragma once

#include <condition_variable>
#include <mutex>

class KSemaphore : public KObject<KSemaphore> {

    public:

        FAILABLE
        KSemaphore(
            __in LONG InitialCount = 0,
            __in LONG MaximumCount = INT32_MAX
            );

        VOID
        Subtract(
            );

        VOID
        Add(
            __in ULONG Count = 1
            );

    private:

        K_DENY_COPY(KSemaphore);

        std::mutex _mutex;
        std::condition_variable _available;
        unsigned _count;
        unsigned const _maximum;

};
