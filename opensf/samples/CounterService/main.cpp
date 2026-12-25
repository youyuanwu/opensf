#include "../TcpServer.h"
#include <asio/experimental/channel.hpp>
#include <mutex>
#include <opensf/async_com.h>

#include "Common/Common.h"
#include "FabricRuntime_.h"
#include "retail/native/ShutdownSignal.h"

namespace
{
    using namespace Common;
    using opensf::com_ptr;
    using opensf::check_hresult;
    using tcp = asio::ip::tcp;
    using Gate = asio::experimental::channel<void(std::error_code)>;
    constexpr wchar_t ServiceType[] = L"CounterServiceType";
    constexpr wchar_t Key[] = L"Count";

    exec::task<uint64_t> Execute(IFabricKeyValueStoreReplica & store, bool increment, Gate & gate)
    {
        // Keep read/modify/commit serialized even while a commit is suspended.
        co_await gate.async_send(std::error_code{}, exec::asio::use_sender);
        KFinally([&] { gate.try_receive([](std::error_code) {}); });

        com_ptr<IFabricTransaction> transaction;
        check_hresult(store.CreateTransaction(transaction.put()));
        auto tx = transaction.get();
        bool committing = false;
        KFinally([&] { if (!committing) { tx->Rollback(); } });

        com_ptr<IFabricKeyValueStoreItemResult> result;
        auto hr = store.Get(tx, Key, result.put());
        bool exists = hr != FABRIC_E_KEY_NOT_FOUND;
        uint64_t value = 0;
        FABRIC_SEQUENCE_NUMBER sequence = 0;
        if (exists)
        {
            check_hresult(hr);
            auto item = result->get_Item();
            if (item->Metadata->ValueSizeInBytes != sizeof(value)) { throw opensf::hresult_error(E_UNEXPECTED); }
            std::memcpy(&value, item->Value, sizeof(value));
            sequence = item->Metadata->SequenceNumber;
        }
        if (!increment) { co_return value; }
        if (value == UINT64_MAX) { throw opensf::hresult_error(E_UNEXPECTED); }
        ++value;
        auto bytes = reinterpret_cast<BYTE const *>(&value);
        check_hresult(exists ? store.Update(tx, Key, sizeof(value), bytes, sequence)
                             : store.Add(tx, Key, sizeof(value), bytes));

        co_await opensf::async_com(
            [tx, &committing](auto callback, auto context)
            {
                auto status = tx->BeginCommit(5000, callback, context);
                committing = SUCCEEDED(status);
                return status;
            },
            [tx](auto context)
            {
                FABRIC_SEQUENCE_NUMBER committed;
                return tx->EndCommit(context, &committed);
            });
        co_return value;
    }

    exec::task<void> Request(tcp::socket socket, IFabricKeyValueStoreReplica & store, Gate & gate)
    {
        std::string line;
        auto count = co_await asio::async_read_until(socket, asio::dynamic_buffer(line, 32), '\n', exec::asio::use_sender);
        line.resize(count);
        if (line == "GET\n" || line == "INCR\n")
        {
            try
            {
                auto value = co_await Execute(store, line == "INCR\n", gate);
                line = std::to_string(value) + "\n";
            }
            catch (opensf::hresult_error const & error)
            {
                line = formatString("ERROR {0:x}\n", error.code());
            }
        }
        else
        {
            line = "ERROR expected GET or INCR\n";
        }
        co_await asio::async_write(socket, asio::buffer(line), exec::asio::use_sender);
    }

    class StoreEvents final : public opensf::implements<IFabricStoreEventHandler>
    {
    public:
        void OnDataLoss() override { std::fprintf(stderr, "Counter replica reported data loss\n"); }
    };

    class CounterReplica final : public opensf::implements<IFabricStatefulServiceReplica>
    {
    public:
        explicit CounterReplica(com_ptr<IFabricKeyValueStoreReplica> && store) : store_(std::move(store)) {}

        HRESULT BeginOpen(FABRIC_REPLICA_OPEN_MODE mode, IFabricStatefulServicePartition * partition,
            IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context) override
        {
            return store_->BeginOpen(mode, partition, callback, context);
        }

        HRESULT EndOpen(IFabricAsyncOperationContext * context, IFabricReplicator ** replicator) override
        {
            return store_->EndOpen(context, replicator);
        }

        HRESULT BeginChangeRole(FABRIC_REPLICA_ROLE role, IFabricAsyncOperationCallback * callback,
            IFabricAsyncOperationContext ** context) override
        {
            StopListening(role);
            return store_->BeginChangeRole(role, callback, context);
        }

        HRESULT EndChangeRole(IFabricAsyncOperationContext * context, IFabricStringResult ** address) override
        {
            com_ptr<IFabricStringResult> storeAddress;
            auto hr = store_->EndChangeRole(context, storeAddress.put());
            if (FAILED(hr)) { return hr; }
            std::lock_guard lock(mutex_);
            if (role_ == FABRIC_REPLICA_ROLE_UNKNOWN) { return FABRIC_E_OBJECT_CLOSED; }
            if (role_ != FABRIC_REPLICA_ROLE_PRIMARY)
            {
                *address = storeAddress.detach();
                return S_OK;
            }
            try
            {
                server_ = std::make_unique<OpenSF::TcpServer>(
                    [store = store_, gate = std::shared_ptr<Gate>{}](tcp::socket socket) mutable
                    {
                        if (!gate) { gate = std::make_shared<Gate>(socket.get_executor(), 1); }
                        return Request(std::move(socket), *store, *gate);
                    });
                return ComStringResult::ReturnStringResult(wformatString("127.0.0.1:{0}", server_->Port()), address);
            }
            catch (std::system_error const & error)
            {
                std::fprintf(stderr, "Counter server failed: %s\n", error.what());
                return E_FAIL;
            }
        }

        HRESULT BeginClose(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context) override
        {
            StopListening();
            return store_->BeginClose(callback, context);
        }

        HRESULT EndClose(IFabricAsyncOperationContext * context) override { return store_->EndClose(context); }

        void Abort() override
        {
            StopListening();
            store_->Abort();
        }

    private:
        void StopListening(FABRIC_REPLICA_ROLE nextRole = FABRIC_REPLICA_ROLE_UNKNOWN)
        {
            std::lock_guard lock(mutex_);
            role_ = nextRole;
            server_.reset();
        }

        com_ptr<IFabricKeyValueStoreReplica> store_;
        FABRIC_REPLICA_ROLE role_ = FABRIC_REPLICA_ROLE_UNKNOWN;
        std::mutex mutex_;
        std::unique_ptr<OpenSF::TcpServer> server_;
    };

    class CounterFactory final : public opensf::implements<IFabricStatefulServiceFactory>
    {
    public:
        HRESULT CreateReplica(LPCWSTR type, FABRIC_URI, ULONG, ::byte const *, FABRIC_PARTITION_ID partition,
            FABRIC_REPLICA_ID replica, IFabricStatefulServiceReplica ** result) override
        {
            if (!result) { return E_POINTER; }
            if (!type || std::wstring_view(type) != ServiceType) { return E_INVALIDARG; }
            com_ptr<IFabricCodePackageActivationContext> activation;
            auto hr = FabricGetActivationContext(__uuidof(IFabricCodePackageActivationContext), activation.put_void());
            if (FAILED(hr)) { return hr; }
            auto work = activation->get_WorkDirectory();
            auto id = Guid(partition).ToString();
            auto path = Path::Combine(work, id + L".log");
            // Keep each partition's sparse KTL log in the node-local application work directory.
            KTLLOGGER_SHARED_LOG_SETTINGS log = {};
            log.ContainerPath = path.c_str();
            log.ContainerId = id.c_str();
            log.LogSize = 512LL * 1024 * 1024;
            log.MaximumNumberStreams = 1536;
            log.CreateFlags = 1;
            FABRIC_KEY_VALUE_STORE_REPLICA_SETTINGS_V2 settings = {work, &log, FABRIC_KEY_VALUE_STORE_NOTIFICATION_MODE_NONE, nullptr};
            FABRIC_REPLICATOR_SETTINGS replication = {};
            replication.Flags = FABRIC_REPLICATOR_ADDRESS;
            replication.ReplicatorAddress = L"127.0.0.1:0";
            auto events = opensf::make<StoreEvents>();
            com_ptr<IFabricKeyValueStoreReplica> store;
            hr = FabricCreateKeyValueStoreReplica_V2(__uuidof(IFabricKeyValueStoreReplica), partition, replica,
                &settings, &replication, events.get(), nullptr, store.put_void());
            if (FAILED(hr)) { std::fprintf(stderr, "Create store failed: %x\n", hr); return hr; }
            *result = opensf::make<CounterReplica>(std::move(store)).detach();
            return S_OK;
        }
    };
}

int main()
{
    if (!ShutdownSignal::Install()) { std::perror("CounterService shutdown handler"); return 1; }
    opensf::com_ptr<IFabricRuntime> runtime;
    auto hr = FabricCreateRuntime(__uuidof(IFabricRuntime), runtime.put_void());
    if (FAILED(hr)) { std::fprintf(stderr, "FabricCreateRuntime failed: %x\n", hr); return 1; }
    auto factory = opensf::make<CounterFactory>();
    hr = runtime->RegisterStatefulServiceFactory(ServiceType, factory.get());
    if (FAILED(hr)) { std::fprintf(stderr, "RegisterStatefulServiceFactory failed: %x\n", hr); return 1; }
    if (!ShutdownSignal::Wait()) { std::perror("CounterService shutdown wait"); return 1; }
    return 0;
}
