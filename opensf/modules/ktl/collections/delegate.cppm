// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

export module opensf.ktl.collections:delegate;

import std;

export template<class Signature>
struct KDelegate;

template<class R, class... Args>
struct KDelegate<R(Args...)>
{
    using Function = std::function<R(Args...)>;
    using Static = R (*)(Args...);

    KDelegate() = default;
    KDelegate(Static function) : _call(function) {}
    explicit KDelegate(Function function) : _call(std::move(function)) {}

    template<class Object, class Base>
    KDelegate(Object* object, R (Base::*method)(Args...)) { Bind(object, method); }

    KDelegate(void* context, R (*function)(void*, Args...)) { Bind(context, function); }

    void Bind(Static function) { _call = function; }

    template<class Object, class Base>
    void Bind(Object* object, R (Base::*method)(Args...))
    {
        _call = [object, method](Args... args) -> R {
            return std::invoke(method, object, std::forward<Args>(args)...);
        };
    }

    void Bind(void* context, R (*function)(void*, Args...))
    {
        _call = std::bind_front(function, context);
    }

    operator bool() const noexcept { return static_cast<bool>(_call); }
    void Reset() noexcept { _call = nullptr; }

    R operator()(Args... args) const
    {
        return _call(std::forward<Args>(args)...);
    }

private:
    Function _call;
};
