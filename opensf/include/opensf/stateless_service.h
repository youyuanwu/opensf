#pragma once

#include <opensf/service.h>

namespace opensf
{
    using stateless_partition = com_ptr<IFabricStatelessServicePartition>;

    template<class Service>
    concept stateless_service = requires(Service & service, stateless_partition const & partition)
    {
        { service.open(partition) } -> std::same_as<exec::task<std::string>>;
        { service.close() } -> std::same_as<exec::task<void>>;
        { service.abort() } noexcept -> std::same_as<void>;
    };

    namespace detail
    {
        template<stateless_service Service, class Scheduler>
        class stateless_adapter final : public service_adapter<IFabricStatelessServiceInstance, Service, Scheduler>
        {
        public:
            using service_adapter<IFabricStatelessServiceInstance, Service, Scheduler>::service_adapter;

            HRESULT __cdecl BeginOpen(IFabricStatelessServicePartition * partition,
                IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context) noexcept override
            {
                if (!context) { return Common::HResultValues::ArgumentNull; }
                *context = nullptr;
                if (!partition) { return Common::HResultValues::ArgumentNull; }
                stateless_partition retained;
                retained.copy_from(partition);
                return begin_async<std::string, open_operation>(this->scheduler_,
                    [this, retained] { return this->service_.open(retained); }, callback, context, this);
            }

            HRESULT __cdecl EndOpen(IFabricAsyncOperationContext * context,
                IFabricStringResult ** address) noexcept override
            {
                return end_address<open_operation>(context, address, this);
            }
        };

        template<stateless_service Service, class Scheduler, class Create>
        class stateless_factory final : public factory_adapter<IFabricStatelessServiceFactory,
            stateless_adapter<Service, Scheduler>, Scheduler, Create>
        {
        public:
            using factory_adapter<IFabricStatelessServiceFactory,
                stateless_adapter<Service, Scheduler>, Scheduler, Create>::factory_adapter;

            HRESULT __cdecl CreateInstance(LPCWSTR type, FABRIC_URI name, ULONG size, ::byte const * data,
                FABRIC_PARTITION_ID partition, FABRIC_INSTANCE_ID id, IFabricStatelessServiceInstance ** result) noexcept override
            {
                return this->create(type, name, size, data, partition, id, result);
            }
        };
    }
}
