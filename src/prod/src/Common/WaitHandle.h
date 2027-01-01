// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <condition_variable>
#include <mutex>
#include <string>
#if !defined(PLATFORM_UNIX)
#include <windows.h>
#endif
#include "Common/ErrorCode.h"
#include "Common/macro.h"
#include "Common/TextTraceComponent.h"
#include "Common/TraceTaskCodes.h"

namespace Common
{
    class TimeSpan;

    template<bool ManualReset>
    class WaitHandle : public Common::TextTraceComponent<TraceTaskCodes::Common>
    {
        DENY_COPY(WaitHandle);

    public:
        WaitHandle(bool initialState = false, std::wstring = L"");
        virtual ~WaitHandle();

        ErrorCode Set();
        bool IsSet();
        ErrorCode Reset();

        bool WaitOne(unsigned int millisecondsTimeout = UINT32_MAX);
        bool WaitOne(TimeSpan timeout);
        ErrorCode Wait(unsigned int millisecondsTimeout = UINT32_MAX);
        ErrorCode Wait(TimeSpan timeout);

#ifndef PLATFORM_UNIX
        ::HANDLE GetHandle() const { return handle_; }
#endif

        void swap(WaitHandle &rhs) throw();

        void Close();

     protected:

        virtual void OnClose() {}
        virtual void OnSetEvent() {}

#ifdef PLATFORM_UNIX
        static constexpr bool UsesNativeEvent = false;
        std::condition_variable cond_;
        std::mutex mutex_;
        bool signaled_ = false;
        bool closed_ = false;
#else
        static constexpr bool UsesNativeEvent = true;
        ::HANDLE handle_;
        bool closed_ = false;
        std::wstring eventName_;
#endif
    };

    using AutoResetEvent = WaitHandle<false>;
    using ManualResetEvent = WaitHandle<true>;
};
