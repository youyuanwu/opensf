#include <future>
#include "Transport/ComponentImports.h"
#include "Transport/Message.h"
#include "Transport/TcpTransportTypes.h"

import boost.ut;
import opensf.servicemodel.deployment;

int main()
{
    using namespace boost::ut;
    using namespace Transport;

    "TcpEndpointPorts"_test = []
    {
        Common::Endpoint endpoint;
        expect(TcpTransportUtility::TryParseEndpointString(L"127.0.0.1:0", endpoint).IsSuccess()) << fatal;
        expect(eq(endpoint.Port, 0)) << fatal;
        expect(TcpTransportUtility::TryParseEndpointString(L"127.0.0.1:65535/replica", endpoint).IsSuccess()) << fatal;
        expect(eq(endpoint.Port, 65535)) << fatal;
        expect(!TcpTransportUtility::IsValidEndpointString(L"127.0.0.1:65536")) << fatal;
        expect(!TcpTransportUtility::IsValidEndpointString(L"127.0.0.1:-1")) << fatal;
        expect(!TcpTransportUtility::IsValidEndpointString(L"127.0.0.1:")) << fatal;
    };

    "TcpLoopbackRoundTrip"_test = []
    {
        auto server = TcpDatagramTransport::Create(L"127.0.0.1:0");
        auto client = TcpDatagramTransport::CreateClient();
        auto received = std::make_shared<std::promise<MessageUPtr>>();
        auto result = received->get_future();

        server->SetMessageHandler([listener = TcpDatagramTransportWPtr(server), received](
            MessageUPtr & request, ISendTarget::SPtr const & sender)
        {
            auto transport = listener.lock();
            ServiceModel::ApplicationIdentifier body;
            if (!transport || request->Action != L"Echo" || !request->GetBody(body))
            {
                received->set_value(nullptr);
                return;
            }

            auto reply = std::make_unique<Message>(body);
            reply->Headers.Add(ActionHeader(L"EchoReply"));
            reply->Headers.Add(RelatesToHeader(request->MessageId));
            if (!transport->SendOneWay(sender, std::move(reply)).IsSuccess())
            {
                received->set_value(nullptr);
            }
        });
        client->SetMessageHandler([received](MessageUPtr & reply, ISendTarget::SPtr const &)
        {
            received->set_value(std::move(reply));
        });

        expect(server->Start().IsSuccess()) << fatal;
        auto stopServer = Common::OnScopeExit([&] { server->Stop(Common::TimeSpan::FromSeconds(2)); });
        expect(client->Start().IsSuccess()) << fatal;
        auto stopClient = Common::OnScopeExit([&] { client->Stop(Common::TimeSpan::FromSeconds(2)); });

        auto target = client->ResolveTarget(server->ListenAddress());
        expect(target != nullptr) << fatal;
        ServiceModel::ApplicationIdentifier const expected(L"Loopback\U0001F30D", 42);
        MessageId const id;
        auto request = std::make_unique<Message>(expected);
        request->Headers.Add(ActionHeader(L"Echo"));
        request->Headers.Add(MessageIdHeader(id));
        expect(client->SendOneWay(target, std::move(request)).IsSuccess()) << fatal;
        expect(result.wait_for(std::chrono::seconds(10)) == std::future_status::ready) << fatal;
        auto reply = result.get();
        expect(reply != nullptr) << "Server could not decode or reply to the request" << fatal;
        expect(reply->Action == L"EchoReply") << fatal;
        expect(reply->RelatesTo == id) << fatal;
        ServiceModel::ApplicationIdentifier actual;
        expect(reply->GetBody(actual)) << fatal;
        expect(actual == expected) << fatal;
    };
}
