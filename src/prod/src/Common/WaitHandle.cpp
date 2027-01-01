// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/WaitHandle.h"
#include "Common/AssertWF.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/StringLiteral.h"
#include "Common/TimeSpan.h"

#include "Common/TracePointer.h"

import std;
import opensf.common.tracing;

using namespace Common;

static const StringLiteral TraceType("WaitHandle");

template <bool ManualReset>
bool WaitHandle<ManualReset>::WaitOne(unsigned int timeout)
{
    return Wait(timeout).IsSuccess();
}

template <bool ManualReset>
bool WaitHandle<ManualReset>::WaitOne(TimeSpan timeout)
{
    return Wait(timeout).IsSuccess();
}

static unsigned int TimeSpanToMilliseconds(TimeSpan timeout)
{
    return (timeout == TimeSpan::MaxValue) ? UINT32_MAX : (unsigned int)timeout.TotalPositiveMilliseconds();
}

template <bool ManualReset>
ErrorCode WaitHandle<ManualReset>::Wait(TimeSpan timeout)
{
    return Wait(TimeSpanToMilliseconds(timeout));
}

template <bool ManualReset>
bool WaitHandle<ManualReset>::IsSet()
{
    return WaitOne(0);
}

#ifdef PLATFORM_UNIX

template <bool ManualReset>
WaitHandle<ManualReset>::WaitHandle(bool initialState, std::wstring) : signaled_(initialState)
{
}

template <bool ManualReset>
WaitHandle<ManualReset>::~WaitHandle()
{
    Close();
}

template <bool ManualReset>
void WaitHandle<ManualReset>::Close() 
{
    {
        std::lock_guard lock(mutex_);
        if (closed_) return;

        closed_ = true;
        signaled_ = true;

        cond_.notify_all();
    }

    OnClose();
}

template <bool ManualReset>
ErrorCode WaitHandle<ManualReset>::Wait(unsigned int timeout)
{
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout);
    WriteNoise(TraceType, "{0}({1}): wait timeout (ms) = {2}", TextTraceThis, ManualReset, timeout);
    std::unique_lock lock(mutex_);
    auto ready = [this] { return signaled_ || closed_; };
    if (timeout == UINT32_MAX)
    {
        cond_.wait(lock, ready);
    }
    else if (!cond_.wait_until(lock, deadline, ready))
    {
        return ErrorCodeValue::Timeout;
    }

    if (!ManualReset) signaled_ = false;

    return ErrorCodeValue::Success;
}

template <bool ManualReset>
void WaitHandle<ManualReset>::swap(WaitHandle &rhs) throw()
{
    if (this == &rhs) return;
    std::scoped_lock lock(mutex_, rhs.mutex_);
    std::swap(signaled_, rhs.signaled_);
    std::swap(closed_, rhs.closed_);
    if (signaled_ || closed_) cond_.notify_all();
    if (rhs.signaled_ || rhs.closed_) rhs.cond_.notify_all();
}

template <bool ManualReset>
ErrorCode WaitHandle<ManualReset>::Set()
{
    WriteNoise(TraceType, "{0}({1}): set", TextTraceThis, ManualReset);

    std::lock_guard lock(mutex_);
    if (closed_) return ErrorCodeValue::Success;

    signaled_ = true;
    OnSetEvent();

    if (ManualReset) cond_.notify_all();
    else cond_.notify_one();
    return ErrorCodeValue::Success;
}

template <bool ManualReset>
ErrorCode WaitHandle<ManualReset>::Reset()
{
    std::lock_guard lock(mutex_);
    if (closed_) return ErrorCodeValue::Success;

    signaled_ = false;

    return ErrorCodeValue::Success;
}

#else

template <bool ManualReset>
WaitHandle<ManualReset>::WaitHandle(bool initialState, std::wstring eventName)
{
    handle_ = CreateEventW(
        nullptr,
        ManualReset ? TRUE : FALSE,
        initialState,
        eventName.empty() ? nullptr : eventName.c_str());

    ASSERT_IFNOT(handle_, "CreateEvent failed: {0}", ErrorCode::FromWin32Error());
}

template <bool ManualReset>
WaitHandle<ManualReset>::~WaitHandle()
{
    Close();
}

template <bool ManualReset>
void WaitHandle<ManualReset>::Close() 
{
    if ( nullptr != handle_)
    {
        closed_ = true;
        OnClose();
        CHK_WBOOL( ::CloseHandle( handle_ ));
        handle_ = nullptr;
    }
}

template <bool ManualReset>
ErrorCode WaitHandle<ManualReset>::Wait(unsigned int timeout)
{
    if (closed_) return ErrorCodeValue::Success;

    Invariant(handle_);

    auto status = ::WaitForSingleObject(handle_, timeout);

    if (status == WAIT_OBJECT_0)
        return ErrorCodeValue::Success;

    if (status == WAIT_TIMEOUT)
        return ErrorCodeValue::Timeout;

    if (status == WAIT_ABANDONED)
        THROW(WinError(status), "object was abandoned");

    THROW(WinError(::GetLastError()), "WaitForSingleObject failed");
}

template <bool ManualReset>
void WaitHandle<ManualReset>::swap(WaitHandle &rhs) throw()
{
    std::swap(handle_, rhs.handle_);
    std::swap(closed_, rhs.closed_);
}

template <bool ManualReset>
ErrorCode WaitHandle<ManualReset>::Set()
{
    ErrorCode err;
    if(!::SetEvent(handle_))
    {
        err = ErrorCode::FromWin32Error();
        TRACE_ERROR_AND_ASSERT(TraceType, "SetEvent failed: {0}", err); 
    }

    return err;
}

template <bool ManualReset>
ErrorCode WaitHandle<ManualReset>::Reset()
{
    ErrorCode err;
    if (!::ResetEvent(handle_))
    {
        err = ErrorCode::FromWin32Error();
        TRACE_ERROR_AND_ASSERT(TraceType, "ResetEvent failed: {0}", err); 
    }

    return err;
}

#endif

namespace Common
{
    template class WaitHandle<false>;
    template class WaitHandle<true>;
}
