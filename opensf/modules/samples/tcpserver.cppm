module;

#include <asio.hpp>

export module opensf.samples.tcpserver;
import std;
import opensf.net;

export namespace OpenSF
{
    class TcpServer
    {
        using tcp = asio::ip::tcp;
        using Handler = std::function<exec::task<void>(tcp::socket)>;

    public:
        explicit TcpServer(Handler handler);
        ~TcpServer();
        unsigned short Port() const { return port_; }

    private:
        void Spawn(exec::task<void> task);
        exec::task<void> Accept();

        exec::asio::asio_thread_pool pool_{1};
        exec::async_scope scope_;
        tcp::acceptor listener_;
        unsigned short const port_;
        Handler handler_;
    };
}
