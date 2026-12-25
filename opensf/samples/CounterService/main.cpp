#include "../TcpServer.h"
#include <asio/experimental/channel.hpp>
#include <mutex>
#include <opensf/key_value_store.h>
#include <opensf/runtime.h>

#include "Common/Common.h"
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

        opensf::transaction transaction(store);
        auto tx = transaction.get();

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

        co_await std::move(transaction).commit();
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

    class CounterReplica
    {
    public:
        explicit CounterReplica(opensf::key_value_store store) : store_(std::move(store)) {}

        exec::task<opensf::replicator> open(opensf::open_mode mode, opensf::stateful_partition partition)
        {
            co_return co_await store_.open(mode, std::move(partition));
        }

        exec::task<std::string> change_role(opensf::replica_role role)
        {
            {
                std::lock_guard lock(mutex_);
                if (closed_) { throw opensf::hresult_error(FABRIC_E_OBJECT_CLOSED); }
                server_.reset();
            }
            auto address = co_await store_.change_role(role);
            std::lock_guard lock(mutex_);
            if (closed_) { throw opensf::hresult_error(FABRIC_E_OBJECT_CLOSED); }
            if (role != opensf::replica_role::primary) { co_return address; }
            server_ = std::make_unique<OpenSF::TcpServer>(
                [store = store_.get(), gate = std::shared_ptr<Gate>{}](tcp::socket socket) mutable
                {
                    if (!gate) { gate = std::make_shared<Gate>(socket.get_executor(), 1); }
                    return Request(std::move(socket), *store, *gate);
                });
            co_return "127.0.0.1:" + std::to_string(server_->Port());
        }

        exec::task<void> close()
        {
            StopListening();
            co_await store_.close();
        }

        void abort() noexcept
        {
            StopListening();
            store_.abort();
        }

    private:
        void StopListening()
        {
            std::lock_guard lock(mutex_);
            closed_ = true;
            server_.reset();
        }

        opensf::key_value_store store_;
        bool closed_ = false;
        std::mutex mutex_;
        std::unique_ptr<OpenSF::TcpServer> server_;
    };

    CounterReplica CreateReplica(opensf::service_context const & info, LPCWSTR work)
    {
        auto id = Guid(info.partition_id).ToString();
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
        return CounterReplica(opensf::key_value_store::create(info, settings, replication,
            []() noexcept { std::fprintf(stderr, "Counter replica reported data loss\n"); }));
    }

    exec::task<opensf::runtime> Start()
    {
        auto runtime = co_await opensf::runtime::create();
        auto activation = co_await opensf::runtime::get_activation_context();
        co_await runtime.register_stateful_service<CounterReplica>(ServiceType,
            [activation](opensf::service_context const & info) { return CreateReplica(info, activation->get_WorkDirectory()); });
        co_return runtime;
    }
}

int main()
try
{
    if (!ShutdownSignal::Install()) { std::perror("CounterService shutdown handler"); return 1; }
    auto runtime = stdexec::sync_wait(Start());
    if (!runtime) { std::fprintf(stderr, "CounterService startup stopped\n"); return 1; }
    if (!ShutdownSignal::Wait()) { std::perror("CounterService shutdown wait"); return 1; }
    return 0;
}
catch (opensf::hresult_error const & error)
{
    std::fprintf(stderr, "CounterService startup failed: %x\n", error.code());
    return 1;
}
