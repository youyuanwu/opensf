/*++

    (c) 2016 by Microsoft Corp. All Rights Reserved.

    KTpl.cpp

    Description:
      Kernel Template Library (KTL): C# TPL-Like Support Definitions

    History:
      richhas          13-JUN-2016         Initial version.

--*/

module;
#define OPENSF_KTL_ABI
#include <cstring>
#include <ktlcommon.h>

module opensf.ktl.tasks;
import std;
import opensf.os.diagnostics;
import opensf.os.process;

using namespace ktl;

namespace
{
    std::mutex providerLock;
    ExceptionDebugInfoProvider* infoProvider = nullptr;
    bool providerInitialized = false;
}

static_assert((sizeof(CancellationToken) == sizeof(CancellationTokenSource::SPtr)), "Unexpected size difference");

Exception::Exception(Exception&& Right) noexcept
    : _status(Right._status), _stack(std::move(Right._stack)),
      _stackSize(std::exchange(Right._stackSize, 0)), _innerExceptionPtr(std::move(Right._innerExceptionPtr))
{}

Exception::Exception(Exception const& Right) noexcept
    : _status(Right._status), _innerExceptionPtr(Right._innerExceptionPtr)
{
    SaveStackTrace(Right._stack.get(), Right._stackSize);
}

Exception& Exception::operator=(Exception&& Right) noexcept
{
    if (this != &Right)
    {
        _status = Right._status;
        _stack = std::move(Right._stack);
        _stackSize = std::exchange(Right._stackSize, 0);
        _innerExceptionPtr = std::move(Right._innerExceptionPtr);
    }
    return *this;
}

Exception& Exception::operator=(Exception const& Right) noexcept
{
    if (this != &Right) { *this = Exception(Right); }
    return *this;
}

void Exception::InvalidException() noexcept
{
    KInvariant(false); // All nested exceptions must derive from ktl::Exception.
}

Exception Exception::ToException(ktl::ExceptionHandle From)
{
    try
    {
        std::rethrow_exception(From);
    }
    catch (Exception const& ex)
    {
        return ex;
    }
    catch (...)
    {
        InvalidException();
        throw;
    }
}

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

        auto names = provider ? opensf::os::stack_symbols{} :
            opensf::os::stack_symbols({current->_stack.get(), current->_stackSize});
        for (std::uint16_t i = 0; i < current->_stackSize; ++i)
        {
            ExceptionDebugInfoProvider::Frame frame;
            if (provider) { frame = provider->Resolve(current->_stack[i]); }
            else { frame.symbol = names[i]; }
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
            InvalidException();
            return false;
        }
    }
}

//* CancellationToken implementation
CancellationToken CancellationToken::None = {};

//* CancellationTokenSource implementation
ktl::StatusCode CancellationTokenSource::Create(/* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Tag, /* [out] */ CancellationTokenSource::SPtr& Result) noexcept
{
    Result = new (Tag, Allocator) CancellationTokenSource();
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

void CancellationTokenSource::Cancel(ktl::StatusCode Reason) noexcept
{
    std::call_once(_cancelOnce, [this, Reason] {
        SetStatus(Reason);
        _cancelWasSet.store(true);
    });
}

bool CancellationTokenSource::GetIsCancellationRequested() const noexcept
{
    return _cancelWasSet.load();
}

CancellationToken CancellationTokenSource::GetToken() noexcept
{
    return CancellationToken(*this);
}

void CancellationTokenSource::ThrowIfCancellationRequested() const
{
    if (GetIsCancellationRequested())
    {
        throw(ktl::Exception(Status()));
    }
}

ktl::StatusCode AwaitableCompletionSource<void>::Create(/* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Tag, /* [out] */ KSharedPtr<AwaitableCompletionSource<void>>& Result) noexcept
{
    return AwaitableCompletionSourceBase::Create<void>(Allocator, Tag, Result);
}

void AwaitableCompletionSource<void>::Set()
{
    if (!TrySet()) { throw ktl::Exception(K_STATUS_API_CLOSED); }
}

bool AwaitableCompletionSource<void>::TrySet() noexcept
{
    if (!TrySetState(SetState::Value)) { return false; }
    _completionSignal.SetEvent();
    return true;
}

ktl::Awaitable<void> AwaitableCompletionSource<void>::GetAwaitable()
{
    if (IsCompleted()) { co_return ThrowIfFailed(); }

    SPtr keepAlive = this;
    auto wait = CreateWaitContext();
    auto status = co_await wait->StartWaitUntilSetAsync(nullptr);
    if (!ktl::status::succeeded(status)) { throw ktl::Exception(status); }
    ThrowIfFailed();
    co_return;
}

AwaitableCompletionSourceBase::AwaitableCompletionSourceBase()
    : _completionSignal(true)
{}

AwaitableCompletionSourceBase::~AwaitableCompletionSourceBase() = default;

KAsyncEvent::WaitContext::SPtr AwaitableCompletionSourceBase::CreateWaitContext()
{
    KAsyncEvent::WaitContext::SPtr wait;
    auto status = _completionSignal.CreateWaitContext(KTL_TAG_Awaitable, GetThisAllocator(), wait);
    if (!ktl::status::succeeded(status)) { throw ktl::Exception(status); }
    return wait;
}

void AwaitableCompletionSourceBase::ThrowIfFailed()
{
    KInvariant(IsCompleted());
    auto state = _setState.load();
    if (state == SetState::Exception) { std::rethrow_exception(_caughtException); }
    if (state == SetState::Canceled) { throw ktl::Exception(ktl::status::cancelled); }
}

void AwaitableCompletionSourceBase::SetException(const ktl::Exception& exception)
{
    if (!TrySetException(exception)) { throw ktl::Exception(K_STATUS_API_CLOSED); }
}

bool AwaitableCompletionSourceBase::TrySetException(const ktl::Exception& exception) noexcept
{
    if (!TrySetState(SetState::Exception)) { return false; }
    _caughtException = std::make_exception_ptr(exception);
    _completionSignal.SetEvent();
    return true;
}

void AwaitableCompletionSourceBase::SetCanceled()
{
    if (!TrySetCanceled()) { throw ktl::Exception(K_STATUS_API_CLOSED); }
}

bool AwaitableCompletionSourceBase::TrySetCanceled() noexcept
{
    if (!TrySetState(SetState::Canceled)) { return false; }
    _completionSignal.SetEvent();
    return true;
}
