// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

export module opensf.ktl.deferred;

import std;
export import opensf.ktl.system;

export template<class Signature>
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
