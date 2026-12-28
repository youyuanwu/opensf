#pragma once

#include <windows.h>
#include "Common/Threadpool.h"

namespace Common::WindowsThreadpool
{
    // Windows swallows worker stack overflows. Keep SEH separate from the RAII scope.
    template<auto callback, class... Args>
    void Invoke(Args... args)
    {
        __try
        {
            callback(args...);
        }
        __except (GetExceptionCode() == EXCEPTION_STACK_OVERFLOW ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
        {
            ::RaiseFailFastException(nullptr, nullptr, 1);
        }
    }

    template<class T>
    void CALLBACK TimerCallback(PTP_CALLBACK_INSTANCE instance, void * context, PTP_TIMER timer)
    {
        Threadpool::CallbackScope scope;
        Invoke<&T::Callback>(instance, context, timer);
    }

    template<class T>
    void CALLBACK WaitCallback(PTP_CALLBACK_INSTANCE instance, void * context, PTP_WAIT wait, TP_WAIT_RESULT result)
    {
        Threadpool::CallbackScope scope;
        Invoke<&T::Callback>(instance, context, wait, result);
    }

    template<auto callback>
    void CALLBACK IoCallback(PTP_CALLBACK_INSTANCE instance, void * context, void * overlapped,
                             ULONG result, ULONG_PTR bytesTransferred, PTP_IO io)
    {
        Threadpool::CallbackScope scope;
        Invoke<callback>(instance, context, overlapped, result, bytesTransferred, io);
    }
}
