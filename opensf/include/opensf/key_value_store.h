#pragma once

#include <chrono>
#include <optional>
#include <span>
#include <utility>
#include <opensf/stateful_service.h>
import opensf.async;
import opensf.fabricruntime.internal;
import opensf.win32.errors;
import opensf.win32.scalars;

namespace opensf
{
    class key_value_item
    {
    public:
        explicit key_value_item(com_ptr<IFabricKeyValueStoreItemResult> result) : result_(std::move(result))
        {
            auto item = result_ ? result_->get_Item() : nullptr;
            if (!item || !item->Metadata || item->Metadata->ValueSizeInBytes < 0 ||
                (item->Metadata->ValueSizeInBytes && !item->Value))
            {
                throw hresult_error(win32::Unexpected);
            }
        }

        std::span<std::byte const> value() const noexcept
        {
            auto item = result_->get_Item();
            return std::as_bytes(std::span(item->Value, static_cast<std::size_t>(item->Metadata->ValueSizeInBytes)));
        }

        FABRIC_SEQUENCE_NUMBER sequence_number() const noexcept { return result_->get_Item()->Metadata->SequenceNumber; }

    private:
        com_ptr<IFabricKeyValueStoreItemResult> result_;
    };

    class transaction
    {
    public:
        explicit transaction(IFabricKeyValueStoreReplica & store)
        {
            store_.copy_from(&store);
            check_hresult(store.CreateTransaction(transaction_.put()));
            if (!transaction_) { throw hresult_error(win32::Unexpected); }
        }

        explicit transaction(com_ptr<IFabricTransaction> value) : transaction_(std::move(value))
        {
            if (!transaction_) { throw hresult_error(Common::HResultValues::ArgumentNull); }
        }

        transaction(transaction &&) noexcept = default;
        ~transaction() { if (transaction_) { transaction_->Rollback(); } }

        IFabricTransaction * get() const noexcept { return transaction_.get(); }

        [[nodiscard]] std::optional<key_value_item> try_get(LPCWSTR key) const
        {
            com_ptr<IFabricKeyValueStoreItemResult> result;
            auto hr = store().Get(get(), key, result.put());
            if (hr == FABRIC_E_KEY_NOT_FOUND) { return std::nullopt; }
            check_hresult(hr);
            return key_value_item(std::move(result));
        }

        void add(LPCWSTR key, std::span<std::byte const> value)
        {
            check_hresult(store().Add(get(), key, value_size(value), reinterpret_cast<BYTE const *>(value.data())));
        }

        void update(LPCWSTR key, std::span<std::byte const> value, FABRIC_SEQUENCE_NUMBER sequence)
        {
            check_hresult(store().Update(get(), key, value_size(value), reinterpret_cast<BYTE const *>(value.data()), sequence));
        }

        void remove(LPCWSTR key, FABRIC_SEQUENCE_NUMBER sequence)
        {
            check_hresult(store().Remove(get(), key, sequence));
        }

        [[nodiscard]] auto commit(std::chrono::milliseconds timeout = std::chrono::seconds(5)) &&
        {
            auto retained = transaction_;
            return detail::timed_async_com<FABRIC_SEQUENCE_NUMBER>(timeout,
                [owner = std::move(*this)](DWORD milliseconds, auto callback, auto context) mutable -> HRESULT
                {
                    if (!owner.transaction_) { return Common::HResultValues::ArgumentNull; }
                    auto hr = owner.transaction_->BeginCommit(milliseconds, callback, context);
                    // Replication may already be in progress. Never roll back after a successful Begin.
                    if (hr >= 0) { owner.transaction_.reset(); }
                    return hr;
                },
                [retained = std::move(retained)](auto context, FABRIC_SEQUENCE_NUMBER & sequence)
                {
                    return retained->EndCommit(context, &sequence);
                });
        }

    private:
        IFabricKeyValueStoreReplica & store() const
        {
            if (!store_ || !transaction_) { throw hresult_error(FABRIC_E_INVALID_OPERATION); }
            return *store_;
        }

        static LONG value_size(std::span<std::byte const> value)
        {
            if (value.empty() || !std::in_range<LONG>(value.size())) { throw hresult_error(Common::HResultValues::InvalidArgument); }
            return static_cast<LONG>(value.size());
        }

        com_ptr<IFabricKeyValueStoreReplica> store_;
        com_ptr<IFabricTransaction> transaction_;
    };

    class key_value_store
    {
        using data_loss_handler = void (*)() noexcept;

        class store_events final : public implements<IFabricStoreEventHandler>
        {
        public:
            explicit store_events(data_loss_handler handler) : handler_(handler) {}
            void __cdecl OnDataLoss() noexcept override { handler_(); }

        private:
            data_loss_handler handler_;
        };

    public:
        explicit key_value_store(com_ptr<IFabricKeyValueStoreReplica> store) : store_(std::move(store))
        {
            if (!store_) { throw hresult_error(Common::HResultValues::ArgumentNull); }
        }

        [[nodiscard]] static key_value_store create(service_context const & info,
            FABRIC_KEY_VALUE_STORE_REPLICA_SETTINGS_V2 const & settings,
            FABRIC_REPLICATOR_SETTINGS const & replication, data_loss_handler on_data_loss)
        {
            if (!on_data_loss) { throw hresult_error(Common::HResultValues::ArgumentNull); }
            auto events = make<store_events>(on_data_loss);
            com_ptr<IFabricKeyValueStoreReplica> store;
            check_hresult(FabricCreateKeyValueStoreReplica_V2(__uuidof(IFabricKeyValueStoreReplica), info.partition_id,
                info.id, &settings, &replication, events.get(), nullptr, store.put_void()));
            return key_value_store(std::move(store));
        }

        com_ptr<IFabricKeyValueStoreReplica> get() const noexcept { return store_; }

        [[nodiscard]] transaction create_transaction() const { return transaction(*store_); }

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
                    if (hr >= 0 && address && address->get_String())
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
