// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

#pragma once

#include <tuple>

template<class Signature>
class KDeferredJump;

template<class R, class... Args>
class KDeferredJump<R(Args...)>
{
    using Callback = KDelegate<R(Args...)>;

    struct Call final : KThreadPool::WorkItem
    {
        Callback callback;
        std::tuple<std::decay_t<Args>...> arguments;

        Call(Callback const& function, Args const&... args) : callback(function), arguments(args...) {}

        void Execute() override
        {
            std::unique_ptr<Call> owner(this);
            std::apply(callback, arguments);
        }
    };

public:
    KDeferredJump(R (*function)(Args...), KAllocator& allocator)
        : _callback(function), _allocator(allocator) {}

    template<class Object>
    KDeferredJump(Object& object, R (Object::*method)(Args...), KAllocator& allocator)
        : _callback(&object, method), _allocator(allocator) {}

    ktl::StatusCode operator()(Args const&... args)
    {
        try
        {
            auto call = std::make_unique<Call>(_callback, args...);
            _allocator.GetKtlSystem().DefaultThreadPool().QueueWorkItem(*call.release());
            return ktl::status::success;
        }
        catch (std::bad_alloc const&) { return ktl::status::insufficient_resources; }
    }

private:
    Callback _callback;
    KAllocator& _allocator;
};

template<class Signature>
class KDeferredCall;

template<class R, class... Args>
class KDeferredCall<R(Args...)> : public KThreadPool::WorkItem
{
    K_DENY_COPY(KDeferredCall);

public:
    explicit KDeferredCall(/* [in] */ KtlSystem& system) : _system(system) {}

    void Bind(R (*function)(Args...)) { _callback.Bind(function); }

    template<class Object>
    void Bind(Object& object, R (Object::*method)(Args...)) { _callback.Bind(&object, method); }

    void operator()(Args const&... args)
    {
        _arguments = std::make_tuple(args...);
        _system.DefaultThreadPool().QueueWorkItem(*this);
    }

    auto& ReturnValue() requires (!std::is_void_v<R>) { return _result; }

private:
    void Execute() override
    {
        if constexpr (std::is_void_v<R>) { std::apply(_callback, _arguments); }
        else { _result = std::apply(_callback, _arguments); }
    }

    KtlSystem& _system;
    KDelegate<R(Args...)> _callback;
    std::tuple<std::decay_t<Args>...> _arguments;
    [[no_unique_address]] std::conditional_t<std::is_void_v<R>, std::tuple<>, R> _result{};
};
