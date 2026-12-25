#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/write.hpp>
#include <array>
#include <chrono>
#include <mutex>
#include <thread>

#include "Common/Common.h"
#include "FabricRuntime.h"
#include "retail/native/ShutdownSignal.h"

namespace
{
    using namespace Common;
    namespace asio = boost::asio;
    using tcp = asio::ip::tcp;
    using SocketError = boost::system::error_code;

    constexpr wchar_t ServiceType[] = L"EchoServiceType";

    class Connection : public std::enable_shared_from_this<Connection>
    {
    public:
        explicit Connection(tcp::socket socket) : socket_(std::move(socket)) {}

        void Read()
        {
            socket_.async_read_some(asio::buffer(buffer_),
                [self = shared_from_this()](SocketError error, size_t count)
                {
                    if (error) { return; }
                    asio::async_write(self->socket_, asio::buffer(self->buffer_, count),
                        [self](SocketError error, size_t)
                        {
                            if (!error) { self->Read(); }
                        });
                });
        }

    private:
        tcp::socket socket_;
        std::array<char, 8192> buffer_;
    };

    class EchoServer
    {
    public:
        EchoServer() : listener_(io_, {asio::ip::address_v4::loopback(), 0}),
            port_(listener_.local_endpoint().port())
        {
            Accept();
            worker_ = std::thread([this] { io_.run(); });
        }

        ~EchoServer()
        {
            io_.stop();
            worker_.join();
        }

        unsigned short Port() const { return port_; }

    private:
        void Accept()
        {
            listener_.async_accept([this](SocketError error, tcp::socket socket)
            {
                if (error)
                {
                    std::fprintf(stderr, "Accept failed: %s\n", error.message().c_str());
                    retry_.expires_after(std::chrono::seconds(1));
                    retry_.async_wait([this](SocketError error) { if (!error) { Accept(); } });
                    return;
                }
                std::make_shared<Connection>(std::move(socket))->Read();
                Accept();
            });
        }

        asio::io_context io_;
        tcp::acceptor listener_;
        unsigned short const port_;
        asio::steady_timer retry_{io_};
        std::thread worker_;
    };

    HRESULT Complete(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context)
    {
        auto operation = make_com<ComCompletedAsyncOperationContext>();
        auto hr = operation->Initialize(nullptr, callback);
        if (FAILED(hr)) { return hr; }
        return ComAsyncOperationContext::StartAndDetach(std::move(operation), context);
    }

    class EchoService : public IFabricStatelessServiceInstance, protected ComUnknownBase
    {
        COM_INTERFACE_LIST1(EchoService, IID_IFabricStatelessServiceInstance, IFabricStatelessServiceInstance)

    public:
        HRESULT BeginOpen(IFabricStatelessServicePartition *, IFabricAsyncOperationCallback * callback,
            IFabricAsyncOperationContext ** context) override
        {
            try
            {
                std::lock_guard lock(mutex_);
                server_ = std::make_unique<EchoServer>();
                address_ = wformatString("127.0.0.1:{0}", server_->Port());
            }
            catch (boost::system::system_error const & error)
            {
                std::fprintf(stderr, "Listen failed: %s\n", error.what());
                return E_FAIL;
            }
            catch (std::system_error const & error)
            {
                std::fprintf(stderr, "Echo worker failed: %s\n", error.what());
                return E_FAIL;
            }
            return Complete(callback, context);
        }

        HRESULT EndOpen(IFabricAsyncOperationContext * context, IFabricStringResult ** address) override
        {
            auto hr = ComCompletedAsyncOperationContext::End(context);
            if (FAILED(hr)) { return hr; }
            return ComStringResult::ReturnStringResult(address_, address);
        }

        HRESULT BeginClose(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context) override
        {
            Abort();
            return Complete(callback, context);
        }

        HRESULT EndClose(IFabricAsyncOperationContext * context) override
        {
            return ComCompletedAsyncOperationContext::End(context);
        }

        void Abort() override
        {
            std::lock_guard lock(mutex_);
            server_.reset();
        }

    private:
        std::mutex mutex_;
        std::unique_ptr<EchoServer> server_;
        std::wstring address_;
    };

    class EchoFactory : public IFabricStatelessServiceFactory, protected ComUnknownBase
    {
        COM_INTERFACE_LIST1(EchoFactory, IID_IFabricStatelessServiceFactory, IFabricStatelessServiceFactory)

    public:
        HRESULT CreateInstance(LPCWSTR type, FABRIC_URI, ULONG, ::byte const *, FABRIC_PARTITION_ID,
            FABRIC_INSTANCE_ID, IFabricStatelessServiceInstance ** instance) override
        {
            if (!instance) { return E_POINTER; }
            if (!type || std::wstring_view(type) != ServiceType) { return E_INVALIDARG; }
            *instance = make_com<EchoService, IFabricStatelessServiceInstance>().DetachNoRelease();
            return S_OK;
        }
    };
}

int main()
{
    if (!ShutdownSignal::Install()) { std::perror("EchoService shutdown handler"); return 1; }
    Common::ComPointer<IFabricRuntime> runtime;
    auto hr = FabricCreateRuntime(IID_IFabricRuntime, runtime.VoidInitializationAddress());
    if (FAILED(hr)) { std::fprintf(stderr, "FabricCreateRuntime failed: %x\n", hr); return 1; }
    auto factory = Common::make_com<EchoFactory>();
    hr = runtime->RegisterStatelessServiceFactory(ServiceType, factory.GetRawPointer());
    if (FAILED(hr)) { std::fprintf(stderr, "RegisterStatelessServiceFactory failed: %x\n", hr); return 1; }
    if (!ShutdownSignal::Wait()) { std::perror("EchoService shutdown wait"); return 1; }
    return 0;
}
