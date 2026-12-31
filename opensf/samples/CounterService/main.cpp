#include <cstdio>
#include <cstdint>

#include "Common/File.h"
#include "Common/Guid.h"
#include "Common/Path.h"
#include "Common/TimeSpan.h"
#include <ktl.h>
#include "retail/native/ShutdownSignal.h"

import std;
import opensf.win32.errors;
import opensf.win32.scalars;
import opensf.fabricruntime.internal;
import opensf.common.formatting;
import opensf.net;
import opensf.runtime;
import opensf.samples.tcpserver;

namespace
{
    using namespace Common;
    using tcp = asio::ip::tcp;
    using Gate = asio::experimental::channel<void(std::error_code)>;
    constexpr wchar_t ServiceType[] = L"CounterServiceType";
    constexpr wchar_t Key[] = L"Count";

    exec::task<std::uint64_t> Execute(opensf::key_value_store const & store, bool increment, Gate & gate)
    {
        // Keep read/modify/commit serialized even while a commit is suspended.
        co_await gate.async_send(std::error_code{}, exec::asio::use_sender);
        KFinally([&] { gate.try_receive([](std::error_code) {}); });

        auto tx = store.create_transaction();
        auto item = tx.try_get(Key);
        std::uint64_t value = 0;
        if (item)
        {
            auto bytes = item->value();
            if (bytes.size() != sizeof(value)) { throw opensf::hresult_error(opensf::win32::Unexpected); }
            std::memcpy(&value, bytes.data(), sizeof(value));
        }
        if (!increment) { co_return value; }
        if (value == UINT64_MAX) { throw opensf::hresult_error(opensf::win32::Unexpected); }
        ++value;
        auto bytes = std::as_bytes(std::span(&value, 1));
        if (item) { tx.update(Key, bytes, item->sequence_number()); }
        else { tx.add(Key, bytes); }

        co_await std::move(tx).commit();
        co_return value;
    }

    exec::task<void> Request(tcp::socket socket, opensf::key_value_store const & store, Gate & gate)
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
                [store = store_, gate = std::shared_ptr<Gate>{}](tcp::socket socket) mutable
                {
                    if (!gate) { gate = std::make_shared<Gate>(socket.get_executor(), 1); }
                    return Request(std::move(socket), store, *gate);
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
