/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    kevent.h

Abstract:

    This file defines a notification event class.

Author:

    Norbert P. Kusters (norbertk) 28-Sep-2010

Environment:

    User mode

Notes:

--*/

#pragma once

#include <chrono>
#include <condition_variable>
#include <mutex>

class KEvent : public KObject<KEvent> {

    public:

        static const std::uint32_t Infinite = 0xFFFFFFFF;

        ~KEvent();

        FAILABLE
        KEvent(
            /* [in] */ bool IsManualReset = true,
            /* [in] */ bool InitialState = false
            );

        void
        SetEvent(
            );

        void
        ResetEvent(
            );

        bool
        WaitUntilSet(
            /* [in][optional] */ std::uint32_t TimeoutInMilliseconds = Infinite
            );

        bool WaitUntil(std::chrono::steady_clock::time_point deadline);

    private:

        K_DENY_COPY(KEvent);

        std::mutex _mutex;
        std::condition_variable _cond;
        unsigned _waiters = 0;
        bool const _manual;
        bool _signaled;
        bool _closed = false;

};


class KAutoResetEvent : public KEvent
{
public:
    KAutoResetEvent() : KEvent(false) {}
};
