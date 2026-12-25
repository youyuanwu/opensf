#include "../TcpServer.h"
#include <array>
#include <mutex>
#include <opensf/runtime.h>

#include "Common/Common.h"
#include "retail/native/ShutdownSignal.h"

namespace
{
    using namespace Common;
    using tcp = asio::ip::tcp;

    constexpr wchar_t ServiceType[] = L"EchoServiceType";

    exec::task<void> Echo(tcp::socket socket)
    {
        std::array<char, 8192> buffer;
        for (;;)
        {
            auto count = co_await socket.async_read_some(asio::buffer(buffer), exec::asio::use_sender);
            co_await asio::async_write(socket, asio::buffer(buffer, count), exec::asio::use_sender);
        }
    }

    HRESULT Complete(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context)
    {
        auto operation = make_com<ComCompletedAsyncOperationContext>();
        auto hr = operation->Initialize(nullptr, callback);
        if (FAILED(hr)) { return hr; }
        return ComAsyncOperationContext::StartAndDetach(std::move(operation), context);
    }

    class EchoService final : public opensf::implements<IFabricStatelessServiceInstance>
    {
    public:
        HRESULT BeginOpen(IFabricStatelessServicePartition *, IFabricAsyncOperationCallback * callback,
            IFabricAsyncOperationContext ** context) override
        {
            try
            {
                std::lock_guard lock(mutex_);
                server_ = std::make_unique<OpenSF::TcpServer>(Echo);
                address_ = wformatString("127.0.0.1:{0}", server_->Port());
            }
            catch (std::system_error const & error)
            {
                std::fprintf(stderr, "Echo server failed: %s\n", error.what());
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
        std::unique_ptr<OpenSF::TcpServer> server_;
        std::wstring address_;
    };

    class EchoFactory final : public opensf::implements<IFabricStatelessServiceFactory>
    {
    public:
        HRESULT CreateInstance(LPCWSTR type, FABRIC_URI, ULONG, ::byte const *, FABRIC_PARTITION_ID,
            FABRIC_INSTANCE_ID, IFabricStatelessServiceInstance ** instance) override
        {
            if (!instance) { return E_POINTER; }
            if (!type || std::wstring_view(type) != ServiceType) { return E_INVALIDARG; }
            *instance = opensf::make<EchoService>().detach();
            return S_OK;
        }
    };

    exec::task<opensf::runtime> Start()
    {
        auto runtime = co_await opensf::runtime::create();
        co_await runtime.register_stateless_service_factory(ServiceType, opensf::make<EchoFactory>());
        co_return runtime;
    }
}

int main()
try
{
    if (!ShutdownSignal::Install()) { std::perror("EchoService shutdown handler"); return 1; }
    auto runtime = stdexec::sync_wait(Start());
    if (!runtime) { std::fprintf(stderr, "EchoService startup stopped\n"); return 1; }
    if (!ShutdownSignal::Wait()) { std::perror("EchoService shutdown wait"); return 1; }
    return 0;
}
catch (opensf::hresult_error const & error)
{
    std::fprintf(stderr, "EchoService startup failed: %x\n", error.code());
    return 1;
}
