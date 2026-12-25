#pragma once

#include <chrono>
#include <vector>
#include <opensf/async_com.h>
#include <opensf/stateful_service.h>
#include <opensf/stateless_service.h>
#include <FabricRuntime.h>

namespace opensf
{
    class runtime
    {
        template<class Interface, class Begin, class End>
        static auto get_context(std::chrono::milliseconds timeout, Begin begin, End end)
        {
            return detail::timed_async_com<com_ptr<Interface>>(timeout, std::move(begin),
                [end](auto context, com_ptr<Interface> & result)
                {
                    auto hr = end(context, result.put_void());
                    return SUCCEEDED(hr) && !result ? E_UNEXPECTED : hr;
                });
        }

        template<class Factory, class Begin, class End>
        auto register_factory(LPCWSTR type, com_ptr<Factory> factory, std::chrono::milliseconds timeout,
            Begin begin, End end) const
        {
            // Copy the UTF-16 name for lazy start without using the system's 32-bit wcslen.
            std::vector<WCHAR> name;
            if (type)
            {
                auto last = type;
                while (*last) { ++last; }
                name.assign(type, last + 1);
            }
            return detail::timed_async_com<>(timeout,
                [instance = instance_, name = std::move(name), factory = std::move(factory), begin]
                (DWORD milliseconds, auto callback, auto context) -> HRESULT
                {
                    if (!instance || name.empty() || !factory) { return E_POINTER; }
                    return (instance.get()->*begin)(name.data(), factory.get(), milliseconds, callback, context);
                },
                [instance = instance_, end](auto context) { return (instance.get()->*end)(context); });
        }

    public:
        runtime() = default;
        explicit runtime(com_ptr<IFabricRuntime> instance) : instance_(std::move(instance)) {}

        [[nodiscard]] static auto create(std::chrono::milliseconds timeout = {},
            com_ptr<IFabricProcessExitHandler> exit_handler = {})
        {
            return detail::timed_async_com<runtime>(timeout,
                [handler = std::move(exit_handler)](DWORD milliseconds, auto callback, auto context)
                {
                    return FabricBeginCreateRuntime(__uuidof(IFabricRuntime), handler.get(), milliseconds, callback, context);
                },
                [](auto context, runtime & result)
                {
                    auto hr = FabricEndCreateRuntime(context, result.instance_.put_void());
                    return SUCCEEDED(hr) && !result.instance_ ? E_UNEXPECTED : hr;
                });
        }

        [[nodiscard]] static auto get_activation_context(std::chrono::milliseconds timeout = {})
        {
            return get_context<IFabricCodePackageActivationContext>(timeout,
                [](DWORD milliseconds, auto callback, auto context)
                {
                    return FabricBeginGetActivationContext(__uuidof(IFabricCodePackageActivationContext),
                        milliseconds, callback, context);
                }, FabricEndGetActivationContext);
        }

        [[nodiscard]] static auto get_node_context(std::chrono::milliseconds timeout = {})
        {
            return get_context<IFabricNodeContextResult2>(timeout, FabricBeginGetNodeContext, FabricEndGetNodeContext);
        }

        [[nodiscard]] static auto get_code_package_activator(std::chrono::milliseconds timeout = {})
        {
            return get_context<IFabricCodePackageActivator>(timeout,
                [](DWORD milliseconds, auto callback, auto context)
                {
                    return FabricBeginGetCodePackageActivator(__uuidof(IFabricCodePackageActivator),
                        milliseconds, callback, context);
                }, FabricEndGetCodePackageActivator);
        }

        [[nodiscard]] auto register_stateless_service_factory(LPCWSTR type,
            com_ptr<IFabricStatelessServiceFactory> factory, std::chrono::milliseconds timeout = {}) const
        {
            return register_factory(type, std::move(factory), timeout,
                &IFabricRuntime::BeginRegisterStatelessServiceFactory, &IFabricRuntime::EndRegisterStatelessServiceFactory);
        }

        [[nodiscard]] auto register_stateful_service_factory(LPCWSTR type,
            com_ptr<IFabricStatefulServiceFactory> factory, std::chrono::milliseconds timeout = {}) const
        {
            return register_factory(type, std::move(factory), timeout,
                &IFabricRuntime::BeginRegisterStatefulServiceFactory, &IFabricRuntime::EndRegisterStatefulServiceFactory);
        }

        [[nodiscard]] auto register_service_group_factory(LPCWSTR type,
            com_ptr<IFabricServiceGroupFactory> factory, std::chrono::milliseconds timeout = {}) const
        {
            return register_factory(type, std::move(factory), timeout,
                &IFabricRuntime::BeginRegisterServiceGroupFactory, &IFabricRuntime::EndRegisterServiceGroupFactory);
        }

        template<stateless_service Service, class Create = detail::construct_service<Service>,
            class Scheduler = decltype(service_scheduler())>
        [[nodiscard]] auto register_stateless_service(LPCWSTR type, Create create = {},
            Scheduler scheduler = service_scheduler()) const
        {
            using factory = detail::stateless_factory<Service, Scheduler, Create>;
            return register_stateless_service_factory(type, make<factory>(type, std::move(scheduler), std::move(create)));
        }

        template<stateful_service Service, class Create = detail::construct_service<Service>,
            class Scheduler = decltype(service_scheduler())>
        [[nodiscard]] auto register_stateful_service(LPCWSTR type, Create create = {},
            Scheduler scheduler = service_scheduler()) const
        {
            using factory = detail::stateful_factory<Service, Scheduler, Create>;
            return register_stateful_service_factory(type, make<factory>(type, std::move(scheduler), std::move(create)));
        }

    private:
        com_ptr<IFabricRuntime> instance_;
    };

    class transaction
    {
    public:
        explicit transaction(IFabricKeyValueStoreReplica & store)
        {
            check_hresult(store.CreateTransaction(transaction_.put()));
            if (!transaction_) { throw hresult_error(E_UNEXPECTED); }
        }

        explicit transaction(com_ptr<IFabricTransaction> value) : transaction_(std::move(value))
        {
            if (!transaction_) { throw hresult_error(E_POINTER); }
        }

        transaction(transaction &&) noexcept = default;
        ~transaction() { if (transaction_) { transaction_->Rollback(); } }

        IFabricTransaction * get() const noexcept { return transaction_.get(); }

        [[nodiscard]] auto commit(std::chrono::milliseconds timeout = std::chrono::seconds(5)) &&
        {
            auto retained = transaction_;
            return detail::timed_async_com<FABRIC_SEQUENCE_NUMBER>(timeout,
                [owner = std::move(*this)](DWORD milliseconds, auto callback, auto context) mutable -> HRESULT
                {
                    if (!owner.transaction_) { return E_POINTER; }
                    auto hr = owner.transaction_->BeginCommit(milliseconds, callback, context);
                    // Replication may already be in progress. Never roll back after a successful Begin.
                    if (SUCCEEDED(hr)) { owner.transaction_.reset(); }
                    return hr;
                },
                [retained = std::move(retained)](auto context, FABRIC_SEQUENCE_NUMBER & sequence)
                {
                    return retained->EndCommit(context, &sequence);
                });
        }

    private:
        com_ptr<IFabricTransaction> transaction_;
    };
}
