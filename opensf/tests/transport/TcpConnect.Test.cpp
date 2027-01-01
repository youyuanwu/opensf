#include "Transport/ComponentImports.h"
#include "Transport/EventTypes.h"
#include "Transport/Message.h"
#include "Transport/TcpIoContext.h"
#include "Transport/TcpTransportTypes.h"
#include "Transport/TcpSendTarget.h"

import std;
import boost.ut;

namespace
{
    boost::ut::suite<"TcpConnect"> const tests = []
    {
        using namespace boost::ut;
        using namespace Transport;
        using namespace std::chrono_literals;
        using asio::ip::tcp;

        auto pauseWorker = [](asio::io_context & context)
        {
            std::promise<void> resume;
            std::promise<void> paused;
            auto ready = paused.get_future();
            asio::post(context, [started = std::move(paused), wait = resume.get_future()]() mutable
            {
                started.set_value();
                wait.wait_for(15s);
            });
            expect(ready.wait_for(5s) == std::future_status::ready) << fatal;
            return resume;
        };

        auto checkPendingConnect = [=](Common::ErrorCodeValue::Enum expected)
        {
            asio::io_context context;
            tcp::acceptor listener(context, {asio::ip::address_v4::loopback(), 0});
            tcp::socket peer(context);
            auto client = TcpDatagramTransport::CreateClient();
            if (expected == Common::ErrorCodeValue::Timeout)
            {
                client->SetConnectionOpenTimeout(Common::TimeSpan::FromMilliseconds(250));
            }
            expect(client->Start().IsSuccess()) << fatal;
            auto stop = Common::OnScopeExit([&] { client->Stop(); });
            Common::Endpoint endpoint(L"127.0.0.1", listener.local_endpoint().port());
            auto target = client->ResolveTarget(endpoint.ToString());
            expect(target != nullptr) << fatal;

            // Let the kernel connect, but hold completion until after abort or timeout.
            auto resume = pauseWorker(TcpIoContext());
            auto release = Common::OnScopeExit([&] { resume.set_value(); });

            auto canceled = std::make_shared<std::promise<bool>>();
            auto result = canceled->get_future();
            auto message = std::make_unique<Message>();
            message->Headers.Add(ActionHeader(L"PendingConnect"));
            message->SetSendStatusCallback([canceled, expected](Common::ErrorCode const & error, MessageUPtr &&)
            {
                canceled->set_value(error.IsError(expected));
            });
            expect(client->SendOneWay(target, std::move(message)).IsSuccess()) << fatal;
            listener.async_accept(peer, [](std::error_code) {});
            context.run_for(5s);
            expect(peer.is_open()) << fatal;

            if (expected == Common::ErrorCodeValue::OperationCanceled)
            {
                static_cast<TcpSendTarget &>(*target).Abort();
            }
            context.restart();
            char byte;
            bool closedWithoutData = false;
            peer.async_read_some(asio::buffer(&byte, 1), [&](std::error_code error, size_t count)
            {
                closedWithoutData = error == asio::error::make_error_code(asio::error::eof) && count == 0;
            });
            context.run_for(5s);
            expect(closedWithoutData);
            expect(result.wait_for(5s) == std::future_status::ready) << fatal;
            expect(result.get());
        };

        "TcpConnect/AbortBeforeConnectCompletion"_test = [=]
        {
            checkPendingConnect(Common::ErrorCodeValue::OperationCanceled);
        };
        "TcpConnect/TimeoutBeforeConnectCompletion"_test = [=]
        {
            checkPendingConnect(Common::ErrorCodeValue::Timeout);
        };

        "TcpConnect/AbortWithReadAndFragmentedWritePending"_test = [=]
        {
            static auto service = Common::make_global<TcpIoService>(1);
            auto client = TcpDatagramTransport::CreateClient();
            client->SetIoService(*service);
            auto server = TcpDatagramTransport::Create(L"127.0.0.1:0");
            auto received = std::make_shared<std::promise<void>>();
            auto ready = received->get_future();
            server->SetMessageHandler([received](MessageUPtr & message, ISendTarget::SPtr const &)
            {
                if (message->Action == L"Ready") received->set_value();
            });
            expect(server->Start().IsSuccess()) << fatal;
            auto stopServer = Common::OnScopeExit([&] { server->Stop(); });
            expect(client->Start().IsSuccess()) << fatal;
            auto stopClient = Common::OnScopeExit([&] { client->Stop(); });
            auto target = client->ResolveTarget(server->ListenAddress());
            auto hello = std::make_unique<Message>();
            hello->Headers.Add(ActionHeader(L"Ready"));
            expect(client->SendOneWay(target, std::move(hello)).IsSuccess()) << fatal;
            expect(ready.wait_for(5s) == std::future_status::ready) << fatal;

            auto resume = pauseWorker(service->context);
            auto released = std::make_shared<std::promise<void>>();
            auto freed = released->get_future();
            auto data = std::make_shared<std::array<std::byte, 1024>>();
            std::vector<Common::const_buffer> fragments(256, {data->data(), data->size()});
            auto message = std::make_unique<Message>(fragments,
                [data, released](auto const &, void *) { released->set_value(); }, nullptr);
            message->Headers.Add(ActionHeader(L"PendingWrite"));
            auto canceled = std::make_shared<std::promise<bool>>();
            auto result = canceled->get_future();
            message->SetSendStatusCallback([canceled](Common::ErrorCode const & error, MessageUPtr &&)
            {
                canceled->set_value(error.IsError(Common::ErrorCodeValue::OperationCanceled));
            });
            expect(client->SendOneWay(target, std::move(message)).IsSuccess()) << fatal;
            static_cast<TcpSendTarget &>(*target).Abort();
            expect(freed.wait_for(0s) == std::future_status::timeout);
            resume.set_value();
            expect(result.wait_for(5s) == std::future_status::ready) << fatal;
            expect(result.get());
            expect(freed.wait_for(5s) == std::future_status::ready);
        };
    };
}
