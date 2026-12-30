/*++

    (c) 2016 by Microsoft Corp. All Rights Reserved.

    KTpl.cpp

    Description:
      Kernel Template Library (KTL): C# TPL-Like Support Definitions

    History:
      richhas          13-JUN-2016         Initial version.

--*/

#include "ktl.h"
#include "KTpl.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <execinfo.h>
#include <mutex>
#include <string_view>

import opensf.os.diagnostics;
import opensf.os.process;

#if defined(K_UseResumable)

using namespace ktl;

namespace
{
    std::mutex providerLock;
    ExceptionDebugInfoProvider* infoProvider = nullptr;
    bool providerInitialized = false;
}

static_assert((sizeof(CancellationToken) == sizeof(CancellationTokenSource::SPtr)), "Unexpected size difference");

void Exception::SetDebugInfoProvider(ExceptionDebugInfoProvider& NewProvider) noexcept
{
    std::lock_guard lock(providerLock);
    if (infoProvider)
    {
        KInvariant(false);
        return;
    }
    infoProvider = &NewProvider;
    providerInitialized = false;
}

void Exception::ClearDebugInfoProvider() noexcept
{
    std::lock_guard lock(providerLock);
    infoProvider = nullptr;
}

void Exception::CaptureStack() noexcept
{
    void* buffer[_maxStackItems + 2];
    auto frames = opensf::os::capture_stack(buffer, 1);
    SaveStackTrace(frames.data(), static_cast<std::uint16_t>(frames.size()));
}

void Exception::SaveStackTrace(void* const* frames, std::uint16_t count) noexcept
{
    _stack.reset(count ? new (std::nothrow) void*[count] : nullptr);
    _stackSize = _stack ? count : 0;
    if (_stack) std::copy_n(frames, count, _stack.get());
}

bool Exception::ToString(/* [out] */ KDynStringA& Result, /* [in][string] */ const char* EolDelimator) noexcept
{
    Result.Clear();
    std::unique_lock lock(providerLock);
    auto* provider = infoProvider;
    if (!provider)
    {
        lock.unlock();
    }
    else if (!providerInitialized)
    {
        provider->Initialize(opensf::os::process_id());
        providerInitialized = true;
    }

    Exception nested;
    auto* current = this;
    for (;;)
    {
        if (!Result.Concat(current == this ? "***** Exception *****" : "***** Nested Exception *****") ||
            !Result.Concat(EolDelimator))
        {
            return false;
        }

        // backtrace_symbols returns one allocation for the entire stack, without source locations.
        std::unique_ptr<char*, decltype(&std::free)> names(nullptr, &std::free);
        if (!provider && current->_stackSize)
        {
            names.reset(::backtrace_symbols(current->_stack.get(), current->_stackSize));
        }
        for (std::uint16_t i = 0; i < current->_stackSize; ++i)
        {
            ExceptionDebugInfoProvider::Frame frame;
            if (provider) { frame = provider->Resolve(current->_stack[i]); }
            else if (names) { frame.symbol = names.get()[i]; }
            if (!frame.symbol || std::string_view(frame.symbol).starts_with("ktl::Exception::Exception"))
            {
                continue;
            }

            char line[24];
            std::snprintf(line, sizeof(line), " Line(%u)", frame.line);
            if ((frame.file && !Result.Concat(frame.file)) || !Result.Concat("!") ||
                !Result.Concat(frame.symbol) || !Result.Concat(line) || !Result.Concat(EolDelimator))
            {
                return false;
            }
        }

        if (!current->_innerExceptionPtr) { return true; }
        try
        {
            std::rethrow_exception(current->_innerExceptionPtr);
        }
        catch (Exception const& ex)
        {
            nested = ex;
            current = &nested;
        }
        catch (...)
        {
            KInvariant(false); // All nested exceptions must derive from ktl::Exception.
            return false;
        }
    }
}

//* CancellationToken implementation
CancellationToken CancellationToken::None = {};

//* CancellationTokenSource implementation
ktl::StatusCode CancellationTokenSource::Create(/* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Tag, /* [out] */ CancellationTokenSource::SPtr& Result) noexcept
{
    Result = _new(Tag, Allocator) CancellationTokenSource();
    if (Result == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    if (!ktl::status::succeeded(Result->Status()))
    {
        // null Result while fetching failure status with no extra AddRefs or Releases; should opt very well
        return (CancellationTokenSource::SPtr(std::move(Result)))->Status();
    }

    return ktl::status::success;
}

CancellationTokenSource::CancellationTokenSource() {}
CancellationTokenSource::~CancellationTokenSource() {}

void CancellationTokenSource::Cancel(ktl::StatusCode Reason) noexcept
{
    if (!_cancelWasSet)
    {
        // First caller thru #1 wins
        SetStatus(Reason);
        _cancelWasSet = true;   // #1
    }
}

bool CancellationTokenSource::GetIsCancellationRequested() const noexcept
{
    return _cancelWasSet;
}

CancellationToken CancellationTokenSource::GetToken() noexcept
{
    return CancellationToken(*this);
}

void CancellationTokenSource::ThrowIfCancellationRequested() const
{
    if (_cancelWasSet)
    {
        throw(ktl::Exception(Status()));
    }
}

ktl::StatusCode AwaitableCompletionSource<void>::Create(/* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Tag, /* [out] */ KSharedPtr<AwaitableCompletionSource<void>>& Result) noexcept
{
    return AwaitableCompletionSourceBase::Create<void>(Allocator, Tag, Result);
}

AwaitableCompletionSource<void>::AwaitableCompletionSource()
    : AwaitableCompletionSourceBase()
{}

AwaitableCompletionSource<void>::~AwaitableCompletionSource()
{}

AwaitableCompletionSourceBase::AwaitableCompletionSourceBase()
    : _completionSignal(true)
{}

AwaitableCompletionSourceBase::~AwaitableCompletionSourceBase()
{}


#endif
