/*++

    (c) 2016 by Microsoft Corp. All Rights Reserved.

    KTpl.h

    Description:
      Kernel Template Library (KTL): C# TPL-Like Support Definitions

    History:
      richhas          13-JUN-2016         Initial version.

--*/

#pragma once

#if defined(K_UseResumable)

#include <atomic>
#include <cstdint>
#include <exception>
#include <memory>
#include <new>

namespace ktl
{
    using ::_delete;

    // KTL serializes provider calls and initializes once per registration.
    class ExceptionDebugInfoProvider
    {
    public:
        struct Frame
        {
            // Strings are borrowed until the next lookup. A null symbol skips this frame.
            char const* symbol = nullptr;
            char const* file = nullptr;
            std::uint32_t line = 0;
        };

        virtual void Initialize(std::uint32_t processId) noexcept {}
        virtual Frame Resolve(void* address) noexcept = 0;
    };

	// Common KTL++ Exception base class definition
    class Exception : public KRTT
    {
        K_RUNTIME_TYPED(Exception);

    private:
        void SaveStackTrace(void* const* frames, std::uint16_t count) noexcept;
        void CaptureStack() noexcept;

        Exception() noexcept
        {
            _status = ktl::status::success;
            _stackSize = 0;
        }

		ktl::StatusCode            _status;
        std::unique_ptr<void*[]> _stack;
        std::uint16_t              _stackSize;
        std::exception_ptr  _innerExceptionPtr;

        static const int                _maxStackItems = 50;

    public:
        template<typename _NestedT>
        Exception(ktl::StatusCode Status, _NestedT const& NestedException) noexcept
        {
            _status = Status;
            _stackSize = 0;
            _innerExceptionPtr = std::make_exception_ptr<_NestedT>(NestedException);
            CaptureStack();
        }

        Exception(ktl::StatusCode Status) noexcept
        {
            _status = Status;
            _stackSize = 0;
            _innerExceptionPtr = nullptr;
            CaptureStack();
        }

        Exception(Exception&& Right) noexcept
        {
            _status = Right._status;
            _stack = std::move(Right._stack);
            _stackSize = Right._stackSize; Right._stackSize = 0;
            _innerExceptionPtr = std::move(Right._innerExceptionPtr);
        }

        Exception(Exception const& Right) noexcept
        {
            _status = Right._status;
            SaveStackTrace(Right._stack.get(), Right._stackSize);
            _innerExceptionPtr = Right._innerExceptionPtr;
        }

        Exception& operator=(Exception&& Right) noexcept
        { 
            if (this == &Right) return *this;
            _status = Right._status;
            _stack = std::move(Right._stack);
            _stackSize = Right._stackSize;
            Right._stackSize = 0;
            _innerExceptionPtr = std::move(Right._innerExceptionPtr);
            return *this;
        }

        Exception& operator=(Exception const& Right) noexcept
        {
            if (this == &Right) return *this;
            _status = Right._status;
            SaveStackTrace(Right._stack.get(), Right._stackSize);
            _innerExceptionPtr = Right._innerExceptionPtr;
            return *this;
        }

        virtual ~Exception() noexcept {}

        ktl::StatusCode GetStatus() const noexcept { return _status; }

        // Utility to recreate an Exception instance from its Handle
        static Exception ToException(ktl::ExceptionHandle From)
        {
            try
            {
                rethrow_exception(From);
            }
            catch (Exception& Ex)
            {
                return Ex;
            }
            catch (...)
            {
                KInvariant(false);          // All exception must derive from ktl::Exception
                throw;
            }
        }

        /// Returns null if no inner exception OR OOM
        template<typename _ExcpT>
        std::unique_ptr<_ExcpT> GetInnerException() const noexcept
        {
            if (!_innerExceptionPtr)
            {
                return {};
            }

            try
            {
                rethrow_exception(_innerExceptionPtr);
            }
            catch (_ExcpT& Ex)
            {
                return std::unique_ptr<_ExcpT>(::new (std::nothrow) _ExcpT(Ex));
            }
            catch (...)
            {
                KInvariant(false);          // All exception must derive from ktl::Exception
                return {};
            }
        }

        bool ToString(/* [out] */ KDynStringA& Result, /* [in][string] */ const char* EolDelimator = "\n") noexcept;

        // The caller owns the provider until ClearDebugInfoProvider returns.
        // Clear before replacing it. Do not reenter these methods or ToString from a provider.
        static void SetDebugInfoProvider(ExceptionDebugInfoProvider& NewProvider) noexcept;
        static void ClearDebugInfoProvider() noexcept;
    };


    //** AwaitableCompletionSource - A multi-Awaitable<> completion distributer
    //
    //  To support the notion that multiple async coroutines would like to suspend via co_wait
    //  until a common completion event is signalled. See C# TaskCompletionSource

    //* Common base class for AwaitableCompletionSource<void> and AwaitableCompletionSource<_RetT>

    template<typename _RetT> class AwaitableCompletionSource;
    class AwaitableCompletionSourceBase : public KShared<AwaitableCompletionSourceBase>, public KObject<AwaitableCompletionSourceBase>
    {
        K_FORCE_SHARED_WITH_INHERITANCE(AwaitableCompletionSourceBase);

        //* Derivation support APIs and types
    protected:
        template<typename _RetT> friend class AwaitableCompletionSource;

        enum class SetState : std::int16_t { Pending, Value, Exception, Canceled };

        //* Common instance state for all AwaitableCompletionSources
    protected:
        std::atomic<SetState> _setState{SetState::Pending};
        KAsyncEvent         _completionSignal;
        std::exception_ptr  _caughtExecption;

    protected:
        inline bool TrySetState(SetState NewState) noexcept
        {
            // Claim the single writer here; the event publishes its result to waiters.
            auto expected = SetState::Pending;
            return _setState.compare_exchange_strong(expected, NewState);
        }

        __declspec(noinline) void ThrowIfExcpetionResult()
        {
            KInvariant(_completionSignal.IsSignaled());         // 06/09/2016
            auto state = _setState.load();
            if (state == SetState::Exception)
            {
                rethrow_exception(_caughtExecption);
            }
            if (state == SetState::Canceled)
            {
                throw(ktl::Exception(ktl::status::cancelled));
            }
        }

        //* Common factory
        template<typename _RetT>
        static ktl::StatusCode Create(/* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Tag, /* [out] */ KSharedPtr<AwaitableCompletionSource<_RetT>>& Result) noexcept;
        
    public:
         //* Common public APIs 
        bool IsCompleted() const noexcept
        {
            return (_completionSignal.IsSignaled() == true);
        }

        void SetException(const ktl::Exception& Exception)
        {
            if (!TrySetState(SetState::Exception))
            {
                throw ktl::Exception(K_STATUS_API_CLOSED);
            }

            _caughtExecption = std::make_exception_ptr(Exception);
            _completionSignal.SetEvent();
        }

        bool TrySetException(const ktl::Exception& Exception) noexcept
        {
            if (!TrySetState(SetState::Exception))
            {
                return false;
            }

            _caughtExecption = std::make_exception_ptr(Exception);
            _completionSignal.SetEvent();
            return true;
        }

        void SetCanceled()
        {
            if (!TrySetState(SetState::Canceled))
            {
                throw ktl::Exception(K_STATUS_API_CLOSED);
            }

            _completionSignal.SetEvent();
        }

        bool TrySetCanceled() noexcept
        {
            if (!TrySetState(SetState::Canceled))
            {
                return false;
            }

            _completionSignal.SetEvent();
            return true;
        }

        bool IsExceptionSet() const noexcept
        {
            return _setState.load() == SetState::Exception;
        }
    };

    //** AwaitableCompletionSource<T> implementation
    template<typename _RetT = void>
    class AwaitableCompletionSource sealed : public AwaitableCompletionSourceBase
    {
        friend class AwaitableCompletionSourceBase;
        K_FORCE_SHARED(AwaitableCompletionSource<_RetT>);

    public:
        static ktl::StatusCode Create(/* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Tag, /* [out] */ KSharedPtr<AwaitableCompletionSource<_RetT>>& Result) noexcept
        {
            return AwaitableCompletionSourceBase::Create<_RetT>(Allocator, Tag, Result);
        }

        //* AwaitableCompletionSource<T> specific APIs
        void SetResult(_RetT Result)
        {
            if (!TrySetState(SetState::Value))
            {
                throw ktl::Exception(K_STATUS_API_CLOSED);
            }

            _returnedValue = Result;
            _completionSignal.SetEvent();
        }

        bool TrySetResult(_RetT Result) noexcept
        {
            if (!TrySetState(SetState::Value))
            {
                return false;
            }

            _returnedValue = Result;
            _completionSignal.SetEvent();
            return true;
        }

        //* API for Awaiter's use after being signalled
        _RetT GetResult()
        {
            ThrowIfExcpetionResult();
            return _returnedValue;
        }

        ktl::Awaitable<_RetT> GetAwaitable()
        {
            if (!this->_completionSignal.IsSignaled())
            {
                KAsyncEvent::WaitContext::SPtr  thisWaitContext;
                ktl::StatusCode status = this->_completionSignal.CreateWaitContext(KTL_TAG_Awaitable, GetThisAllocator(), thisWaitContext);
                if (!ktl::status::succeeded(status))
                {
                    throw(ktl::Exception(status));
                }

				_RetT	getResultResult;
				{
					// Make sure 'this' is stable across the co_await below
					AwaitableCompletionSource::SPtr myThis = this;
					co_await thisWaitContext->StartWaitUntilSetAsync(nullptr);
					getResultResult = GetResult();
				}
				//*** this is not stable at this point!!!
				co_return getResultResult;
            }

            // Already completed - no need for a KAsyncEvent::WaitContext
			co_await suspend_never{};		// Make sure the compiler does not throw any exceptions sync to this call
            co_return GetResult();
        }

    private:
        _RetT   _returnedValue;
    };

    template<typename _RetT>
    AwaitableCompletionSource<_RetT>::AwaitableCompletionSource()
        : AwaitableCompletionSourceBase()
    {}

    template<typename _RetT>
    AwaitableCompletionSource<_RetT>::~AwaitableCompletionSource()
    {}

    //* Implementation of AwaitableCompletionSource<void>
    template<>
    class AwaitableCompletionSource<void> sealed : public AwaitableCompletionSourceBase
    {
        friend class AwaitableCompletionSourceBase;
        K_FORCE_SHARED(AwaitableCompletionSource);

    public:
        // Factory for instances
        static ktl::StatusCode Create(/* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Tag, /* [out] */ AwaitableCompletionSource<void>::SPtr& Result) noexcept;

        //** AwaitableCompletionSource<void> specoific APIs
        void Set()
        {
            if (!TrySetState(SetState::Value))
            {
                throw ktl::Exception(K_STATUS_API_CLOSED);
            }

            _completionSignal.SetEvent();
        }

        bool TrySet() noexcept
        {
            if (!TrySetState(SetState::Value))
            {
                return false;
            }

            _completionSignal.SetEvent();
            return true;
        }

        ktl::Awaitable<void> GetAwaitable()
        {
            if (!this->_completionSignal.IsSignaled())
            {
                KAsyncEvent::WaitContext::SPtr  thisWaitContext;
                ktl::StatusCode status = this->_completionSignal.CreateWaitContext(KTL_TAG_Awaitable, GetThisAllocator(), thisWaitContext);
                if (!ktl::status::succeeded(status))
                {
                    throw(ktl::Exception(status));
                }

				{
					// Make sure 'this' is stable across the co_await below
					AwaitableCompletionSource::SPtr myThis = this;
					co_await thisWaitContext->StartWaitUntilSetAsync(nullptr);
						ThrowIfExcpetionResult();
				}
				//*** this is not stable at this point!!!
				co_return;
            }

            // Already completed - no need for a KAsyncEvent::WaitContext
		    co_await suspend_never{};		// Make sure the compiler does not throw any exceptions sync to this call
            ThrowIfExcpetionResult();
            co_return;
        }
    };

    //* Common Factory implementation for both AwaitableCompletionSource<void> and AwaitableCompletionSource<T>
    template<typename _RetT>
    ktl::StatusCode AwaitableCompletionSourceBase::Create(/* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Tag, /* [out] */ KSharedPtr<AwaitableCompletionSource<_RetT>>& Result) noexcept
    {
        Result = _new(Tag, Allocator) AwaitableCompletionSource<_RetT>();
        if (Result == nullptr)
        {
            return ktl::status::insufficient_resources;
        }

        if (!ktl::status::succeeded(Result->Status()))
        {
            typename AwaitableCompletionSource<_RetT>::SPtr bad = std::move(Result);
            return bad->Status();
        }

        return ktl::status::success;
    }


    //* CancellationToken support
    //
    //  The following types (CancellationTokenSource and CancellationToken) mimic a simple and useful subset of their
    //  CLR counterparts. The main difference is that the Exception model wrt ThrowIfCancellationRequested() is different.
    //  In this implementation, there is a fixed exception thrown (ktl::Exception) where the NTSTATUS in that exception is
    //  supplied via Cancel();
    //
    struct CancellationToken;

    //* CancellationTokenSource definition
    class CancellationTokenSource sealed : public KShared<CancellationTokenSource>, public KObject<CancellationTokenSource>
    {
        K_FORCE_SHARED(CancellationTokenSource);

    public: // Application API - See MSDN CLR CancellationTokenSource docs
        static ktl::StatusCode Create(/* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Tag, /* [out] */ CancellationTokenSource::SPtr& Result) noexcept;

        // Any NTSTATUS - defaulted to STATUS_CANCELLED
        // Will be carried in the ktl::Exception thrown by CancellationToken::ThrowIfCancellationRequested()
        //
        void Cancel(ktl::StatusCode Reason = ktl::status::cancelled) noexcept;

                                                        __declspec(property(get = GetIsCancellationRequested)) 
        bool IsCancellationRequested;   /* ImpBy */     bool GetIsCancellationRequested() const noexcept;
                                                        __declspec(property(get = GetToken)) 
        CancellationToken Token;        /* ImpBy */     CancellationToken GetToken() noexcept;

    public: // Test support API
        using KShared<CancellationTokenSource>::_RefCount;

    private:
        friend struct CancellationToken;
        void ThrowIfCancellationRequested() const;

    private:
        bool volatile   _cancelWasSet = false;
    };

    //* CancelationToken imp: Just a CancellationTokenSource::SPtr with a few extra Props and methods
    //  to match the CLR model
    struct CancellationToken sealed : private KSharedPtr<CancellationTokenSource>
    {
    public:
        inline
        CancellationToken() : KSharedPtr<CancellationTokenSource>(nullptr) {}

                                                    __declspec(property(get = GetIsCancellationRequested)) 
        bool IsCancellationRequested;   /* ImpBy */ inline bool GetIsCancellationRequested() const noexcept
        {
            if (RawPtr() != nullptr)
            {
                return (*this)->IsCancellationRequested;
            }
            return false;
        }

        inline
        void ThrowIfCancellationRequested() const
        {
            if (RawPtr() != nullptr)
            {
                (*this)->ThrowIfCancellationRequested();
            }
        }

        static CancellationToken None;

    public: // Test support API
        using KSharedPtr<CancellationTokenSource>::Reset;   // Allow CancellationToken relationship to its CTS to be broken

    private:
        friend class CancellationTokenSource;

        inline
        CancellationToken(/* [in] */ CancellationTokenSource& OwningToken) : CancellationTokenSource::SPtr(&OwningToken) {}
    };
}

#endif
