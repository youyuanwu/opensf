#pragma once

#include <mutex>
#include <optional>
#include <exec/start_detached.hpp>
#include <stdexec/execution.hpp>
#include <opensf/com.h>
#ifdef OPENSF_IMPORT_FABRIC_TYPES
import opensf.fabriccommon;
#else
#include <FabricCommon.h>
#endif

namespace opensf::detail
{
    inline HRESULT exception_hresult(std::exception_ptr error) noexcept
    {
        if (!error) { return E_FAIL; }
        try { std::rethrow_exception(error); }
        catch (hresult_error const & e) { return e.code(); }
        catch (std::bad_alloc const &) { return E_OUTOFMEMORY; }
        catch (...) { return E_FAIL; }
    }

    // Never downcast a foreign COM context. Check the private IID, operation
    // type and originating service before transferring a result.
    struct __declspec(uuid("b8cfa29c-8efd-4a19-acb2-b60c30883f58")) async_result : IUnknown
    {
        virtual HRESULT STDMETHODCALLTYPE take(void const * key, IUnknown * owner, void * result) noexcept = 0;
    };

    template<class T, class Tag>
    class async_context final : public implements<IFabricAsyncOperationContext, async_result>
    {
    public:
        static inline char key;

        async_context(IFabricAsyncOperationCallback * callback, IUnknown * owner) noexcept
        {
            callback_.copy_from(callback);
            owner_.copy_from(owner);
        }

        BOOLEAN STDMETHODCALLTYPE IsCompleted() noexcept override
        {
            std::lock_guard lock(mutex_);
            if (!completed_) { observed_pending_ = true; }
            return completed_;
        }

        BOOLEAN STDMETHODCALLTYPE CompletedSynchronously() noexcept override
        {
            // SF's Begin path and callback must agree even if they race.
            std::lock_guard lock(mutex_);
            if (!completed_) { observed_pending_ = true; }
            return !observed_pending_;
        }

        HRESULT STDMETHODCALLTYPE get_Callback(IFabricAsyncOperationCallback ** result) noexcept override
        {
            std::lock_guard lock(mutex_);
            return callback_.copy_to(result);
        }

        HRESULT STDMETHODCALLTYPE Cancel() noexcept override
        {
            com_ptr<async_context> keep_alive;
            keep_alive.copy_from(this);
            stop_.request_stop();
            return S_OK;
        }

        auto token() const noexcept { return stop_.get_token(); }

        template<class... Args>
        void succeed(Args &&... args)
        {
            static_assert(sizeof...(Args) == (std::is_void_v<T> ? 0 : 1));
            value_.emplace(std::forward<Args>(args)...);
            complete(S_OK);
        }

        void complete(HRESULT hr) noexcept
        {
            {
                std::lock_guard lock(mutex_);
                status_ = SUCCEEDED(hr) && !value_ ? E_UNEXPECTED : hr;
                completed_ = true;
            }
            // Invoke may call End, Cancel, or release the caller's last reference.
            if (callback_) { callback_->Invoke(this); }
            com_ptr<IFabricAsyncOperationCallback> release;
            std::lock_guard lock(mutex_);
            release = std::move(callback_);
        }

        HRESULT STDMETHODCALLTYPE take(void const * expected, IUnknown * owner, void * result) noexcept override
        {
            if (expected != &key || owner != owner_.get()) { return E_INVALIDARG; }
            {
                std::lock_guard lock(mutex_);
                if (!completed_) { return FABRIC_E_OPERATION_NOT_COMPLETE; }
                if (ended_) { return FABRIC_E_INVALID_OPERATION; }
                ended_ = true;
            }
            if (FAILED(status_)) { return status_; }
            if constexpr (!std::is_void_v<T>)
            {
                try { *static_cast<T *>(result) = std::move(*value_); }
                catch (...) { return exception_hresult(std::current_exception()); }
            }
            return S_OK;
        }

    private:
        std::mutex mutex_;
        bool observed_pending_ = false;
        bool completed_ = false;
        bool ended_ = false;
        HRESULT status_ = FABRIC_E_OPERATION_NOT_COMPLETE;
        struct empty {};
        std::optional<std::conditional_t<std::is_void_v<T>, empty, T>> value_;
        com_ptr<IFabricAsyncOperationCallback> callback_;
        com_ptr<IUnknown> owner_;
        stdexec::inplace_stop_source stop_;
    };
}

namespace opensf
{
    template<class T = void, class Tag = void, class Scheduler, class Start>
    HRESULT begin_async(Scheduler const & scheduler, Start && start, IFabricAsyncOperationCallback * callback,
        IFabricAsyncOperationContext ** context, IUnknown * owner = nullptr) noexcept
    {
        if (!context) { return E_POINTER; }
        *context = nullptr;
        try
        {
            auto state = make_self<detail::async_context<T, Tag>>(callback, owner);
            auto work = stdexec::starts_on(scheduler, stdexec::let_value(stdexec::just(), std::forward<Start>(start)))
                | stdexec::then([state](auto &&... values)
                {
                    state->succeed(std::forward<decltype(values)>(values)...);
                })
                | stdexec::upon_error([state](auto const & error) noexcept
                {
                    using Error = std::remove_cvref_t<decltype(error)>;
                    if constexpr (std::same_as<Error, std::exception_ptr>)
                    {
                        state->complete(detail::exception_hresult(error));
                    }
                    else if constexpr (std::same_as<Error, hresult_error>) { state->complete(error.code()); }
                    else if constexpr (std::same_as<Error, std::bad_alloc>) { state->complete(E_OUTOFMEMORY); }
                    else { state->complete(E_FAIL); }
                })
                | stdexec::upon_stopped([state]() noexcept { state->complete(E_ABORT); });
            // The sender owns its operation and keeps the context alive through Invoke.
            exec::start_detached(std::move(work), stdexec::prop{stdexec::get_stop_token, state->token()});
            *context = state.detach();
            return S_OK;
        }
        catch (...) { return detail::exception_hresult(std::current_exception()); }
    }

    template<class T = void, class Tag = void>
    HRESULT end_async(IFabricAsyncOperationContext * context, T * result = nullptr, IUnknown * owner = nullptr) noexcept
    {
        if (!context || (!std::is_void_v<T> && !result)) { return E_POINTER; }
        com_ptr<detail::async_result> operation;
        auto hr = context->QueryInterface(__uuidof(detail::async_result), operation.put_void());
        if (FAILED(hr)) { return E_INVALIDARG; }
        return operation->take(&detail::async_context<T, Tag>::key, owner, result);
    }
}
