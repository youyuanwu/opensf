#include <future>
#include <boost/test/unit_test.hpp>
#include "ServiceModel/ApplicationIdentifier.h"
#include "Transport/Message.h"
#include "Transport/TcpTransportTypes.h"

import std;

namespace Transport
{
    BOOST_AUTO_TEST_CASE(TcpEndpointPorts)
    {
        Common::Endpoint endpoint;
        BOOST_REQUIRE(TcpTransportUtility::TryParseEndpointString(L"127.0.0.1:0", endpoint).IsSuccess());
        BOOST_REQUIRE_EQUAL(endpoint.Port, 0);
        BOOST_REQUIRE(TcpTransportUtility::TryParseEndpointString(L"127.0.0.1:65535/replica", endpoint).IsSuccess());
        BOOST_REQUIRE_EQUAL(endpoint.Port, 65535);
        BOOST_REQUIRE(!TcpTransportUtility::IsValidEndpointString(L"127.0.0.1:65536"));
        BOOST_REQUIRE(!TcpTransportUtility::IsValidEndpointString(L"127.0.0.1:-1"));
        BOOST_REQUIRE(!TcpTransportUtility::IsValidEndpointString(L"127.0.0.1:"));
    }

    BOOST_AUTO_TEST_CASE(TcpLoopbackRoundTrip)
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

        BOOST_REQUIRE(server->Start().IsSuccess());
        KFinally([&] { server->Stop(Common::TimeSpan::FromSeconds(2)); });
        BOOST_REQUIRE(client->Start().IsSuccess());
        KFinally([&] { client->Stop(Common::TimeSpan::FromSeconds(2)); });

        auto target = client->ResolveTarget(server->ListenAddress());
        BOOST_REQUIRE(target);
        ServiceModel::ApplicationIdentifier const expected(L"Loopback\U0001F30D", 42);
        MessageId const id;
        auto request = std::make_unique<Message>(expected);
        request->Headers.Add(ActionHeader(L"Echo"));
        request->Headers.Add(MessageIdHeader(id));
        BOOST_REQUIRE(client->SendOneWay(target, std::move(request)).IsSuccess());
        BOOST_REQUIRE(result.wait_for(std::chrono::seconds(10)) == std::future_status::ready);
        auto reply = result.get();
        BOOST_REQUIRE_MESSAGE(reply, "Server could not decode or reply to the request");
        BOOST_REQUIRE(reply->Action == L"EchoReply");
        BOOST_REQUIRE(reply->RelatesTo == id);
        ServiceModel::ApplicationIdentifier actual;
        BOOST_REQUIRE(reply->GetBody(actual));
        BOOST_REQUIRE(actual == expected);
    }
}
