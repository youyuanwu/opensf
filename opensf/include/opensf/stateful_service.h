#pragma once

#include <opensf/service.h>
import opensf.win32.errors;

namespace opensf
{
    using stateful_partition = com_ptr<IFabricStatefulServicePartition>;
    using replicator = com_ptr<IFabricReplicator>;

    enum class open_mode
    {
        create = FABRIC_REPLICA_OPEN_MODE_NEW,
        existing = FABRIC_REPLICA_OPEN_MODE_EXISTING
    };

    enum class replica_role
    {
        none = FABRIC_REPLICA_ROLE_NONE,
        primary = FABRIC_REPLICA_ROLE_PRIMARY,
        idle_secondary = FABRIC_REPLICA_ROLE_IDLE_SECONDARY,
        active_secondary = FABRIC_REPLICA_ROLE_ACTIVE_SECONDARY
    };

    template<class Service>
    concept stateful_service = requires(Service & service, open_mode mode, stateful_partition const & partition, replica_role role)
    {
        { service.open(mode, partition) } -> std::same_as<exec::task<replicator>>;
        { service.change_role(role) } -> std::same_as<exec::task<std::string>>;
        { service.close() } -> std::same_as<exec::task<void>>;
        { service.abort() } noexcept -> std::same_as<void>;
    };

    namespace detail
    {
        template<stateful_service Service, class Scheduler>
        class stateful_adapter final : public service_adapter<IFabricStatefulServiceReplica, Service, Scheduler>
        {
        public:
            using service_adapter<IFabricStatefulServiceReplica, Service, Scheduler>::service_adapter;

            HRESULT __cdecl BeginOpen(FABRIC_REPLICA_OPEN_MODE mode, IFabricStatefulServicePartition * partition,
                IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context) noexcept override
            {
                if (!context) { return Common::HResultValues::ArgumentNull; }
                *context = nullptr;
                if (!partition) { return Common::HResultValues::ArgumentNull; }
                stateful_partition retained;
                retained.copy_from(partition);
                return begin_async<replicator, open_operation>(this->scheduler_,
                    [this, mode, retained] { return this->service_.open(static_cast<open_mode>(mode), retained); },
                    callback, context, this);
            }

            HRESULT __cdecl EndOpen(IFabricAsyncOperationContext * context,
                IFabricReplicator ** result) noexcept override
            {
                if (!result) { return Common::HResultValues::ArgumentNull; }
                *result = nullptr;
                replicator value;
                auto hr = end_async<replicator, open_operation>(context, &value, this);
                if (hr < 0) { return hr; }
                if (!value) { return win32::Unexpected; }
                *result = value.detach();
                return Common::HResultValues::Success;
            }

            HRESULT __cdecl BeginChangeRole(FABRIC_REPLICA_ROLE role, IFabricAsyncOperationCallback * callback,
                IFabricAsyncOperationContext ** context) noexcept override
            {
                return begin_async<std::string, role_operation>(this->scheduler_,
                    [this, role] { return this->service_.change_role(static_cast<replica_role>(role)); },
                    callback, context, this);
            }

            HRESULT __cdecl EndChangeRole(IFabricAsyncOperationContext * context,
                IFabricStringResult ** address) noexcept override
            {
                return end_address<role_operation>(context, address, this);
            }
        };

        template<stateful_service Service, class Scheduler, class Create>
        class stateful_factory final : public factory_adapter<IFabricStatefulServiceFactory,
            stateful_adapter<Service, Scheduler>, Scheduler, Create>
        {
        public:
            using factory_adapter<IFabricStatefulServiceFactory,
                stateful_adapter<Service, Scheduler>, Scheduler, Create>::factory_adapter;

            HRESULT __cdecl CreateReplica(LPCWSTR type, FABRIC_URI name, ULONG size, ::byte const * data,
                FABRIC_PARTITION_ID partition, FABRIC_REPLICA_ID id, IFabricStatefulServiceReplica ** result) noexcept override
            {
                return this->create(type, name, size, data, partition, id, result);
            }
        };
    }
}
