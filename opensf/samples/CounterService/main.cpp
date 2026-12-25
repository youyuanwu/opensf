#include "../TcpServer.h"
#include <boost/asio/read_until.hpp>
#include <mutex>

#include "Common/Common.h"
#include "FabricRuntime_.h"
#include "retail/native/ShutdownSignal.h"

namespace
{
    using namespace Common;
    namespace asio = boost::asio;
    using tcp = asio::ip::tcp;
    constexpr wchar_t ServiceType[] = L"CounterServiceType";
    constexpr wchar_t Key[] = L"Count";

    HRESULT Execute(IFabricKeyValueStoreReplica & store, bool increment, uint64_t & value)
    {
        ComPointer<IFabricTransaction> transaction;
        auto hr = store.CreateTransaction(transaction.InitializationAddress());
        if (FAILED(hr)) { return hr; }
        auto tx = transaction.GetRawPointer();
        bool committing = false;
        KFinally([&] { if (!committing) { tx->Rollback(); } });

        ComPointer<IFabricKeyValueStoreItemResult> result;
        hr = store.Get(tx, Key, result.InitializationAddress());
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
        ComPointer<IFabricAsyncOperationContext> context;
        hr = tx->BeginCommit(5000, callback, context.InitializationAddress());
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

        void Read(ComPointer<IFabricKeyValueStoreReplica> const & store)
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
                        auto hr = Execute(*store.GetRawPointer(), line == "INCR\n", value);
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

    class StoreEvents : public IFabricStoreEventHandler, protected ComUnknownBase
    {
        COM_INTERFACE_LIST1(StoreEvents, IID_IFabricStoreEventHandler, IFabricStoreEventHandler)
    public:
        void OnDataLoss() override { std::fprintf(stderr, "Counter replica reported data loss\n"); }
    };

    class CounterReplica : public IFabricStatefulServiceReplica, protected ComUnknownBase
    {
        COM_INTERFACE_LIST1(CounterReplica, IID_IFabricStatefulServiceReplica, IFabricStatefulServiceReplica)
    public:
        explicit CounterReplica(ComPointer<IFabricKeyValueStoreReplica> && store) : store_(std::move(store)) {}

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
            ComPointer<IFabricStringResult> storeAddress;
            auto hr = store_->EndChangeRole(context, storeAddress.InitializationAddress());
            if (FAILED(hr)) { return hr; }
            std::lock_guard lock(mutex_);
            if (role_ == FABRIC_REPLICA_ROLE_UNKNOWN) { return FABRIC_E_OBJECT_CLOSED; }
            if (role_ != FABRIC_REPLICA_ROLE_PRIMARY)
            {
                *address = storeAddress.DetachNoRelease();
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

        ComPointer<IFabricKeyValueStoreReplica> store_;
        FABRIC_REPLICA_ROLE role_ = FABRIC_REPLICA_ROLE_UNKNOWN;
        std::mutex mutex_;
        std::unique_ptr<OpenSF::TcpServer> server_;
    };

    class CounterFactory : public IFabricStatefulServiceFactory, protected ComUnknownBase
    {
        COM_INTERFACE_LIST1(CounterFactory, IID_IFabricStatefulServiceFactory, IFabricStatefulServiceFactory)
    public:
        HRESULT CreateReplica(LPCWSTR type, FABRIC_URI, ULONG, ::byte const *, FABRIC_PARTITION_ID partition,
            FABRIC_REPLICA_ID replica, IFabricStatefulServiceReplica ** result) override
        {
            if (!result) { return E_POINTER; }
            if (!type || std::wstring_view(type) != ServiceType) { return E_INVALIDARG; }
            ComPointer<IFabricCodePackageActivationContext> activation;
            auto hr = FabricGetActivationContext(IID_IFabricCodePackageActivationContext, activation.VoidInitializationAddress());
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
            auto events = make_com<StoreEvents>();
            ComPointer<IFabricKeyValueStoreReplica> store;
            hr = FabricCreateKeyValueStoreReplica_V2(IID_IFabricKeyValueStoreReplica, partition, replica,
                &settings, &replication, events.GetRawPointer(), nullptr, store.VoidInitializationAddress());
            if (FAILED(hr)) { std::fprintf(stderr, "Create store failed: %x\n", hr); return hr; }
            *result = make_com<CounterReplica, IFabricStatefulServiceReplica>(std::move(store)).DetachNoRelease();
            return S_OK;
        }
    };
}

int main()
{
    if (!ShutdownSignal::Install()) { std::perror("CounterService shutdown handler"); return 1; }
    Common::ComPointer<IFabricRuntime> runtime;
    auto hr = FabricCreateRuntime(IID_IFabricRuntime, runtime.VoidInitializationAddress());
    if (FAILED(hr)) { std::fprintf(stderr, "FabricCreateRuntime failed: %x\n", hr); return 1; }
    auto factory = Common::make_com<CounterFactory>();
    hr = runtime->RegisterStatefulServiceFactory(ServiceType, factory.GetRawPointer());
    if (FAILED(hr)) { std::fprintf(stderr, "RegisterStatefulServiceFactory failed: %x\n", hr); return 1; }
    if (!ShutdownSignal::Wait()) { std::perror("CounterService shutdown wait"); return 1; }
    return 0;
}
