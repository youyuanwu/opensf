#include "../TcpServer.h"
#include <boost/asio/read_until.hpp>
#include <mutex>

#include "Common/Common.h"
#include "FabricRuntime_.h"
#include <opensf/com.h>
#include "retail/native/ShutdownSignal.h"

namespace
{
    using namespace Common;
    using opensf::com_ptr;
    namespace asio = boost::asio;
    using tcp = asio::ip::tcp;
    constexpr wchar_t ServiceType[] = L"CounterServiceType";
    constexpr wchar_t Key[] = L"Count";

    HRESULT Execute(IFabricKeyValueStoreReplica & store, bool increment, uint64_t & value)
    {
        com_ptr<IFabricTransaction> transaction;
        auto hr = store.CreateTransaction(transaction.put());
        if (FAILED(hr)) { return hr; }
        auto tx = transaction.get();
        bool committing = false;
        KFinally([&] { if (!committing) { tx->Rollback(); } });

        com_ptr<IFabricKeyValueStoreItemResult> result;
        hr = store.Get(tx, Key, result.put());
        bool exists = hr != FABRIC_E_KEY_NOT_FOUND;
        FABRIC_SEQUENCE_NUMBER sequence = 0;
        if (exists)
        {
            if (FAILED(hr)) { return hr; }
            auto item = result->get_Item();
            if (item->Metadata->ValueSizeInBytes != sizeof(value)) { return E_UNEXPECTED; }
            std::memcpy(&value, item->Value, sizeof(value));
            sequence = item->Metadata->SequenceNumber;
        }
        else
        {
            value = 0;
        }
        if (!increment) { return S_OK; }
        if (value == UINT64_MAX) { return E_UNEXPECTED; }
        ++value;
        auto bytes = reinterpret_cast<BYTE const *>(&value);
        hr = exists ? store.Update(tx, Key, sizeof(value), bytes, sequence) : store.Add(tx, Key, sizeof(value), bytes);
        if (FAILED(hr)) { return hr; }

        // Only the sample's TCP worker waits for commit, never a Fabric callback.
        auto waiter = std::make_shared<ComAsyncOperationWaiter>();
        auto callback = waiter->GetAsyncOperationCallback([weak = std::weak_ptr(waiter), transaction](IFabricAsyncOperationContext * context)
        {
            FABRIC_SEQUENCE_NUMBER committed;
            auto result = transaction->EndCommit(context, &committed);
            if (auto active = weak.lock())
            {
                active->SetHRESULT(result);
                active->Set();
            }
        });
        com_ptr<IFabricAsyncOperationContext> context;
        hr = tx->BeginCommit(5000, callback, context.put());
        if (FAILED(hr)) { return hr; }
        committing = true;
        if (!waiter->WaitOne(6000))
        {
            context->Cancel();
            return FABRIC_E_TIMEOUT;
        }
        return waiter->GetHRESULT();
    }

    class Request : public std::enable_shared_from_this<Request>
    {
    public:
        explicit Request(tcp::socket socket) : socket_(std::move(socket)) {}

        void Read(com_ptr<IFabricKeyValueStoreReplica> const & store)
        {
            asio::async_read_until(socket_, asio::dynamic_buffer(line_, 32), '\n',
                [self = shared_from_this(), store](boost::system::error_code error, size_t count)
                {
                    if (error) { return; }
                    auto & line = self->line_;
                    line.resize(count);
                    if (line == "GET\n" || line == "INCR\n")
                    {
                        uint64_t value;
                        auto hr = Execute(*store, line == "INCR\n", value);
                        line = SUCCEEDED(hr) ? std::to_string(value) + "\n" : formatString("ERROR {0:x}\n", hr);
                    }
                    else
                    {
                        line = "ERROR expected GET or INCR\n";
                    }
                    asio::async_write(self->socket_, asio::buffer(line),
                        [self](boost::system::error_code error, size_t)
                        {
                            if (error) { std::fprintf(stderr, "Counter reply failed: %s\n", error.message().c_str()); }
                        });
                });
        }

    private:
        tcp::socket socket_;
        std::string line_;
    };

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
                server_ = std::make_unique<OpenSF::TcpServer>([store = store_](tcp::socket socket) {
                    std::make_shared<Request>(std::move(socket))->Read(store);
                });
                return ComStringResult::ReturnStringResult(wformatString("127.0.0.1:{0}", server_->Port()), address);
            }
            catch (boost::system::system_error const & error)
            {
                std::fprintf(stderr, "Counter listen failed: %s\n", error.what());
                return E_FAIL;
            }
            catch (std::system_error const & error)
            {
                std::fprintf(stderr, "Counter worker failed: %s\n", error.what());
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
