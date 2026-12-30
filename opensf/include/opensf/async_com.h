#pragma once

#include <chrono>
#include <mutex>
#include <optional>
#include <stdexec/execution.hpp>
import opensf.com;
import opensf.fabriccommon;
import opensf.win32.errors;
import opensf.win32.scalars;

namespace opensf::detail
{
    template<class Operation>
    class async_callback final : public implements<IFabricAsyncOperationCallback>
    {
    public:
        void __cdecl Invoke(IFabricAsyncOperationContext * context) noexcept override
        {
            std::unique_lock lock(mutex_);
            if (notified_) { return; }
            notified_ = true;
            valid_ = context != nullptr;
            drain(lock);
        }

        // Begin and Cancel may both invoke us inline. Publish the operation only
        // after Begin and stop registration, and never call End inside Cancel.
        void arm(Operation * operation) noexcept
        {
            std::unique_lock lock(mutex_);
            operation_ = operation;
            drain(lock);
        }

        void cancel(IFabricAsyncOperationContext * context) noexcept
        {
            std::unique_lock lock(mutex_);
            if (notified_) { return; }
            cancelling_ = true;
            lock.unlock();
            // Cancel is advisory (e.g. transaction commit). Only End decides the result.
            auto hr = context->Cancel();
            lock.lock();
            cancelling_ = false;
            cancelRequested_ = hr >= 0;
            drain(lock);
        }

    private:
        void drain(std::unique_lock<std::mutex> & lock) noexcept
        {
            if (!operation_ || !notified_ || cancelling_) { return; }
            auto operation = std::exchange(operation_, nullptr);
            lock.unlock();
            operation->finish(valid_, cancelRequested_);
        }

        std::mutex mutex_;
        Operation * operation_ = nullptr;
        bool notified_ = false;
        bool valid_ = false;
        bool cancelling_ = false;
        bool cancelRequested_ = false;
    };

    template<class Begin, class End, class... Values>
    struct async_sender
    {
        using sender_concept = stdexec::sender_tag;
        using completion_signatures = stdexec::completion_signatures<
            stdexec::set_value_t(Values...), stdexec::set_error_t(hresult_error),
            stdexec::set_error_t(std::exception_ptr), stdexec::set_stopped_t()>;

        template<class Receiver>
        struct operation
        {
            using operation_state_concept = stdexec::operation_state_tag;
            using token = stdexec::stop_token_of_t<stdexec::env_of_t<Receiver const &>>;

            struct request_stop
            {
                operation * owner;
                void operator()() const noexcept
                {
                    owner->callback->cancel(owner->context.get());
                }
            };

            using registration = stdexec::stop_callback_for_t<token, request_stop>;
            static_assert(std::is_nothrow_constructible_v<registration, token &, request_stop>);

            Begin begin;
            End end;
            Receiver receiver;
            std::tuple<Values...> values{};
            com_ptr<async_callback<operation>> callback = make_self<async_callback<operation>>();
            com_ptr<IFabricAsyncOperationContext> context;
            std::optional<registration> stop;

            void start() noexcept
            {
                auto cancellation = stdexec::get_stop_token(stdexec::get_env(receiver));
                if (cancellation.stop_requested())
                {
                    stdexec::set_stopped(std::move(receiver));
                    return;
                }

                HRESULT hr;
                try
                {
                    IFabricAsyncOperationCallback * cb = callback.get();
                    hr = begin(cb, context.put());
                }
                catch (...)
                {
                    context.reset();
                    stdexec::set_error(std::move(receiver), std::current_exception());
                    return;
                }
                if (hr < 0 || !context)
                {
                    context.reset();
                    stdexec::set_error(std::move(receiver), hresult_error(hr < 0 ? hr : Common::HResultValues::InvalidArgument));
                    return;
                }

                if (context->CompletedSynchronously())
                {
                    callback->Invoke(context.get());
                }
                else
                {
                    // Registration also observes a stop requested during Begin.
                    stop.emplace(cancellation, request_stop{this});
                }
                callback->arm(this);
            }

            void finish(bool valid, bool cancelRequested) noexcept
            {
                stop.reset();
                // Completion may synchronously destroy the connected operation.
                auto keepAlive = std::move(callback);
                auto completed = std::move(context);
                HRESULT hr = Common::HResultValues::InvalidArgument;
                if (valid)
                {
                    try
                    {
                        hr = std::apply([&](auto &... outputs)
                        {
                            return end(completed.get(), outputs...);
                        }, values);
                    }
                    catch (...)
                    {
                        stdexec::set_error(std::move(receiver), std::current_exception());
                        return;
                    }
                }
                if (cancelRequested && hr == Common::HResultValues::OperationCanceled)
                {
                    stdexec::set_stopped(std::move(receiver));
                }
                else if (hr < 0)
                {
                    stdexec::set_error(std::move(receiver), hresult_error(hr));
                }
                else
                {
                    std::apply([&](auto &... outputs)
                    {
                        stdexec::set_value(std::move(receiver), std::move(outputs)...);
                    }, values);
                }
            }
        };

        Begin begin;
        End end;

        template<class Receiver>
        auto connect(Receiver receiver) &&
        {
            return operation<Receiver>{std::move(begin), std::move(end), std::move(receiver)};
        }
    };
}

namespace opensf
{
    template<class... Values, class Begin, class End>
    [[nodiscard]] auto async_com(Begin begin, End end)
    {
        return detail::async_sender<Begin, End, Values...>{std::move(begin), std::move(end)};
    }

    namespace detail
    {
        template<class... Values, class Begin, class End>
        auto timed_async_com(std::chrono::milliseconds timeout, Begin begin, End end)
        {
            return async_com<Values...>(
                [timeout, begin = std::move(begin)](auto callback, auto context) mutable -> HRESULT
                {
                    if (timeout.count() < 0 || timeout.count() >= win32::Infinite) { return Common::HResultValues::InvalidArgument; }
                    return begin(static_cast<DWORD>(timeout.count()), callback, context);
                },
                std::move(end));
        }
    }
}
