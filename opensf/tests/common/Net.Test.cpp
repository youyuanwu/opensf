#include <exec/asio/asio_thread_pool.hpp>
#include <exec/asio/use_sender.hpp>
#include <exec/task.hpp>

import boost.ut;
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
