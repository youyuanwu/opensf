import std;
import boost.ut;
import opensf.net;
import opensf.samples.tcpserver;

namespace
{
    using asio::ip::tcp;

    struct Session
    {
        std::atomic<int> & closed;
        ~Session() { ++closed; }
    };
}

int main()
{
    using namespace boost::ut;

    "TcpHandoffFragmentedWriteAndHalfClose"_test = []
    {
        using namespace std::chrono_literals;
        using opensf::os::socket_handle;
        using opensf::os::socket_protocol;
        asio::io_context setup, data;
        tcp::endpoint loopback(asio::ip::address_v4::loopback(), 0);
        socket_handle listening;
        expect(socket_handle::supports_family(tcp::v4().family())) << fatal;
        expect(!listening.open(socket_protocol::tcp, tcp::v4().family())) << fatal;
        std::error_code reuseError;
        expect(!listening.bind_listener(*loopback.data(), static_cast<int>(loopback.size()), reuseError)) << fatal;
        expect(!reuseError && !listening.listen(8)) << fatal;
        tcp::endpoint address;
        auto length = listening.local_address(*address.data(), static_cast<int>(address.capacity()));
        expect(length.has_value()) << fatal;
        address.resize(*length);
        expect(address.address().is_loopback() && address.port() != 0) << fatal;
        socket_handle duplicate;
        expect(!duplicate.open(socket_protocol::tcp, tcp::v4().family())) << fatal;
        expect(duplicate.bind_listener(*address.data(), static_cast<int>(address.size()), reuseError)
            == std::errc::address_in_use);
        opensf::net::tcp_listener listener(setup);
        expect(!listener.assign(tcp::v4(), std::move(listening))) << fatal;
        opensf::net::tcp_socket client(setup);
        socket_handle native;
        expect(!native.open(socket_protocol::tcp, tcp::v4().family())) << fatal;
        expect(!native.bind(*loopback.data(), static_cast<int>(loopback.size()))) << fatal;
        expect(!client.assign(tcp::v4(), std::move(native))) << fatal;

        socket_handle accepted;
        bool connected = false;
        listener.async_accept([&](std::error_code ec, socket_handle peer, tcp::endpoint remote)
        {
            if (!ec && remote.address().is_loopback()) accepted = std::move(peer);
        });
        client.async_connect(address, [&](std::error_code ec) { connected = !ec; });
        setup.run_for(3s);
        expect(accepted.get() != socket_handle::invalid && connected) << fatal;
        expect(!accepted.set_no_delay(true));
        expect(!accepted.enable_keepalive(30s));
        expect(!accepted.enable_receive_scaling());
        for (auto kind : {opensf::os::socket_buffer::receive, opensf::os::socket_buffer::send})
        {
            expect(!accepted.set_buffer_size(kind, 16384)) << fatal;
            auto size = accepted.buffer_size(kind);
            expect(size && *size >= 16384);
        }

        opensf::net::tcp_socket sender(data), receiver(data);
        std::error_code error;
        auto handle = client.release(error);
        expect(!error && !sender.assign(tcp::v4(), std::move(handle))) << fatal;
        expect(!receiver.assign(tcp::v4(), std::move(accepted))) << fatal;

        // Exceed one native scatter/gather transfer and verify the byte order.
        std::array<char, 2049> sent{};
        std::vector<asio::const_buffer> fragments;
        for (auto & byte : sent)
        {
            byte = static_cast<char>(fragments.size() % 127);
            fragments.emplace_back(&byte, 1);
        }
        std::array<char, 113> chunk{};
        asio::mutable_buffer buffers[] = {{chunk.data(), 11}, {chunk.data() + 11, chunk.size() - 11}};
        std::vector<char> received;
        bool wrote = false, eof = false;
        std::function<void()> read = [&]
        {
            receiver.async_read_some(buffers, [&](std::error_code ec, std::size_t n)
            {
                if (ec) return;
                if (!n) { eof = true; return; }
                received.insert(received.end(), chunk.begin(), chunk.begin() + n);
                read();
            });
        };
        read();
        sender.async_write(fragments, [&](std::error_code ec, std::size_t n)
        {
            wrote = !ec && n == sent.size() && !sender.shutdown_send();
        });
        data.run_for(3s);
        expect(wrote && eof && std::ranges::equal(sent, received)) << fatal;

        data.restart();
        bool readCanceled = false, writeCanceled = false;
        sender.async_read_some(buffers, [&](std::error_code ec, std::size_t n)
        {
            readCanceled = ec == std::errc::operation_canceled && n == 0;
        });
        expect(!sender.close());
        receiver.async_write(fragments, [&](std::error_code ec, std::size_t)
        {
            writeCanceled = ec == std::errc::operation_canceled;
        });
        expect(!receiver.close());
        data.run_for(3s);
        expect(readCanceled && writeCanceled);
    };

    "ClosingTcpListenerCancelsAccept"_test = []
    {
        asio::io_context context;
        tcp::acceptor bound(context, {asio::ip::address_v4::loopback(), 0});
        opensf::net::tcp_listener listener(context);
        expect(!listener.assign(tcp::v4(), opensf::os::socket_handle(bound.release()))) << fatal;
        bool canceled = false;
        listener.async_accept([&](std::error_code ec, opensf::os::socket_handle peer, tcp::endpoint)
        {
            canceled = ec == std::errc::operation_canceled && peer.get() == opensf::os::socket_handle::invalid;
        });
        expect(!listener.close());
        context.run_for(std::chrono::seconds(3));
        expect(canceled);
    };

    "ShutdownDrainsSessionsWithPendingReads"_test = []
    {
        asio::io_context io;
        tcp::socket first(io), second(io);
        std::latch started(2);
        std::atomic<int> closed = 0;
        std::atomic<int> completed = 0;
        {
            OpenSF::TcpServer server([&](tcp::socket socket) -> exec::task<void>
            {
                Session session{closed};
                std::string line;
                started.count_down();
                co_await asio::async_read_until(socket, asio::dynamic_buffer(line, 32), '\n', exec::asio::use_sender);
                ++completed;
            });
            tcp::endpoint address(asio::ip::address_v4::loopback(), server.Port());
            first.connect(address);
            second.connect(address);
            started.wait();
            expect(eq(closed.load(), 0));
        }
        expect(eq(closed.load(), 2));
        expect(eq(completed.load(), 0));
    };

    "StopCancelsPendingAccept"_test = []
    {
        exec::asio::asio_thread_pool pool(1);
        tcp::acceptor listener(pool.get_executor(), {asio::ip::address_v4::loopback(), 0});
        stdexec::inplace_stop_source source;
        auto accept = listener.async_accept(exec::asio::use_sender) | stdexec::write_env(
            stdexec::prop{stdexec::get_stop_token, source.get_token()});
        auto stop = stdexec::schedule(pool.get_scheduler()) | stdexec::then([&] { source.request_stop(); });
        expect(!stdexec::sync_wait(stdexec::when_all(std::move(accept), std::move(stop))));
    };
}
