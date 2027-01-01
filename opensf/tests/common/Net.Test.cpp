import std;
import boost.ut;
import opensf.net;
import opensf.os.socket;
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

    "TcpHandlesMoveFromSetupToDataContext"_test = []
    {
        using namespace std::chrono_literals;
        using opensf::os::socket_handle;
        asio::io_context setup, data;
        tcp::acceptor listener(setup, {asio::ip::address_v4::loopback(), 0});
        tcp::socket client(setup), peer(setup);
        socket_handle native;
        expect(!native.open(opensf::os::socket_protocol::tcp, tcp::v4().family())) << fatal;
        client.assign(tcp::v4(), native.get());
        native.release();
        client.non_blocking(true);

        bool accepted = false, connected = false;
        listener.async_accept(peer, [&](std::error_code ec) { accepted = !ec; });
        client.async_connect(listener.local_endpoint(), [&](std::error_code ec) { connected = !ec; });
        setup.run_for(3s);
        expect(accepted && connected) << fatal;

        // Transport passes both sockets through the native owner before starting data I/O.
        auto handoff = [&](tcp::socket & source)
        {
            socket_handle owner(source.release());
            tcp::socket destination(data);
            destination.assign(tcp::v4(), owner.get());
            owner.release();
            return destination;
        };
        auto sender = handoff(client);
        auto receiver = handoff(peer);
        char sent = 'x', received = 0;
        bool wrote = false, read = false;
        receiver.async_read_some(asio::buffer(&received, 1),
            [&](std::error_code ec, std::size_t n) { read = !ec && n == 1; });
        sender.async_write_some(asio::buffer(&sent, 1),
            [&](std::error_code ec, std::size_t n) { wrote = !ec && n == 1; });
        data.run_for(3s);
        expect(wrote && read && received == sent);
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
