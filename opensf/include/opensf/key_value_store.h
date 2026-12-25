#pragma once

#include <opensf/async_com.h>
#include <opensf/stateful_service.h>
#include <FabricRuntime_.h>

namespace opensf
{
    class key_value_store
    {
        using data_loss_handler = void (*)() noexcept;

        class store_events final : public implements<IFabricStoreEventHandler>
        {
        public:
            explicit store_events(data_loss_handler handler) : handler_(handler) {}
            void STDMETHODCALLTYPE OnDataLoss() noexcept override { handler_(); }

        private:
            data_loss_handler handler_;
        };

    public:
        explicit key_value_store(com_ptr<IFabricKeyValueStoreReplica> store) : store_(std::move(store))
        {
            if (!store_) { throw hresult_error(E_POINTER); }
        }

        [[nodiscard]] static key_value_store create(service_context const & info,
            FABRIC_KEY_VALUE_STORE_REPLICA_SETTINGS_V2 const & settings,
            FABRIC_REPLICATOR_SETTINGS const & replication, data_loss_handler on_data_loss)
        {
            if (!on_data_loss) { throw hresult_error(E_POINTER); }
            auto events = make<store_events>(on_data_loss);
            com_ptr<IFabricKeyValueStoreReplica> store;
            check_hresult(FabricCreateKeyValueStoreReplica_V2(__uuidof(IFabricKeyValueStoreReplica), info.partition_id,
                info.id, &settings, &replication, events.get(), nullptr, store.put_void()));
            return key_value_store(std::move(store));
        }

        com_ptr<IFabricKeyValueStoreReplica> get() const noexcept { return store_; }

        [[nodiscard]] auto open(open_mode mode, stateful_partition partition) const
        {
            return async_com<replicator>(
                [store = store_, mode, partition = std::move(partition)](auto callback, auto context)
                {
                    return store->BeginOpen(static_cast<FABRIC_REPLICA_OPEN_MODE>(mode), partition.get(), callback, context);
                },
                [store = store_](auto context, replicator & result)
                {
                    return store->EndOpen(context, result.put());
                });
        }

        [[nodiscard]] auto change_role(replica_role role) const
        {
            return async_com<std::string>(
                [store = store_, role](auto callback, auto context)
                {
                    return store->BeginChangeRole(static_cast<FABRIC_REPLICA_ROLE>(role), callback, context);
                },
                [store = store_](auto context, std::string & result)
                {
                    com_ptr<IFabricStringResult> address;
                    auto hr = store->EndChangeRole(context, address.put());
                    if (SUCCEEDED(hr) && address && address->get_String())
                    {
                        result = detail::to_utf8(address->get_String());
                    }
                    return hr;
                });
        }

        [[nodiscard]] auto close() const
        {
            return async_com(
                [store = store_](auto callback, auto context) { return store->BeginClose(callback, context); },
                [store = store_](auto context) { return store->EndClose(context); });
        }

        void abort() const noexcept { store_->Abort(); }

    private:
        com_ptr<IFabricKeyValueStoreReplica> store_;
    };
}
