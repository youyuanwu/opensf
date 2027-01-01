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

        auto checkPendingConnect = [](Common::ErrorCodeValue::Enum expected)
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
            std::promise<void> resume;
            auto release = Common::OnScopeExit([&] { resume.set_value(); });
            std::promise<void> paused;
            auto ready = paused.get_future();
            asio::post(TcpIoContext(), [started = std::move(paused), wait = resume.get_future()]() mutable
            {
                started.set_value();
                wait.wait_for(15s);
            });
            expect(ready.wait_for(5s) == std::future_status::ready) << fatal;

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
                closedWithoutData = error.value() == asio::error::eof && count == 0;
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
    };
}
