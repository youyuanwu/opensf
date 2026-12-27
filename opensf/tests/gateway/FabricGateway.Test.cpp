#include "Common/ConfigSettings.h"
#include "Common/ConfigSettingsConfigStore.h"
#include "Common/CompletedAsyncOperation.h"
#include "Common/FabricNodeConfig.h"
#include "Common/TestPortHelper.h"
#include "FabricGateway/FabricGateway.h"
#include "Naming/GatewayProxyTypes.h"
#include "client/ClientServerTransport/QueryMessageTypes.h"
#include "Naming/BroadcastRequestEntry.h"
#include "Naming/GatewayEventSource.h"
#include "Naming/EntreeServiceIpcChannelBase.h"
#include "Naming/EntreeServiceToProxyIpcChannel.h"
#include "Naming/IGatewayManager.h"
#include "Naming/TestGatewayManager.h"
#include <boost/test/unit_test.hpp>

import std;
import opensf.common.tracing;

namespace FabricGatewayTests
{
    using namespace Common;
    using namespace ClientServerTransport;
    using namespace Transport;

    static AsyncOperationSPtr Wait(auto begin)
    {
        auto done = std::make_shared<ManualResetEvent>();
        auto operation = begin([done](AsyncOperationSPtr const &) { done->Set(); });
        BOOST_REQUIRE(done->WaitOne(TimeSpan::FromSeconds(15)));
        return operation;
    }

    BOOST_AUTO_TEST_CASE(RejectHttpBeforeConnectingToNaming)
    {
        auto savedStore = Config::Test_DefaultConfigStore();
        KFinally([&] { Config::SetConfigStore(savedStore); });
        for (auto section : { L"HttpGateway", L"ApplicationGateway/Http" })
        {
            auto settings = std::make_shared<ConfigSettingsConfigStore>(ConfigSettings());
            ConfigParameter parameter;
            parameter.Name = L"IsEnabled";
            parameter.Value = L"true";
            settings->Set(section, std::move(parameter));
            Config::SetConfigStore(settings);

            FabricGateway::GatewaySPtr gateway;
            BOOST_REQUIRE(FabricGateway::Gateway::Create(
                std::make_shared<FabricNodeConfig>(), L"127.0.0.1:0", gateway).IsSuccess());
            ErrorCode failure;
            gateway->RegisterFailedEvent([&failure](ErrorCode const & error) { failure = error; });
            auto operation = Wait([&](AsyncCallback const & callback) {
                return gateway->BeginOpen(TimeSpan::FromSeconds(10), callback);
            });
            BOOST_CHECK(operation->CompletedSynchronously);
            BOOST_CHECK(gateway->EndOpen(operation).IsError(ErrorCodeValue::NotImplemented));
            BOOST_CHECK(failure.IsError(ErrorCodeValue::NotImplemented));
        }
    }

    BOOST_AUTO_TEST_CASE(InProcessGatewayTcpRequests)
    {
        auto const timeout = TimeSpan::FromSeconds(10);
        auto root = std::make_shared<ComponentRoot>();
        auto config = std::make_shared<FabricNodeConfig>();
        USHORT port;
        TestPortHelper::GetPorts(1, port);
        auto const address = wformatString("127.0.0.1:{0}", port);
        config->ClientConnectionAddress = address;

        Federation::NodeInstance const instance(Federation::NodeId::MinNodeId, 42);
        std::wstring const name = L"Node-\U0001F680";
        Naming::GatewayEventSource events;
        Naming::EntreeServiceToProxyIpcChannel ipc(*root, L"127.0.0.1:0", instance, name, events);
        BOOST_REQUIRE(ipc.Open().IsSuccess());
        KFinally([&] { ipc.Abort(); });

        auto manager = Naming::TestGatewayManager::CreateGatewayManager(config, *root);
        auto open = Wait([&](AsyncCallback const & callback) {
            return manager->BeginActivateGateway(ipc.TransportListenAddress, timeout, callback, root->CreateAsyncOperationRoot());
        });
        auto error = manager->EndActivateGateway(open);
        BOOST_REQUIRE_MESSAGE(error.IsSuccess(), formatString("Gateway open failed: {0}", error));
        KFinally([&] { manager->AbortGateway(); });

        auto client = DatagramTransportFactory::CreateTcpClient();
        RequestReply requests(*root, client);
        Demuxer demuxer(*root, client);
        requests.Open();
        demuxer.SetReplyHandler(requests);
        KFinally([&] { client->Stop(); demuxer.Abort(); requests.Close(); });
        BOOST_REQUIRE(demuxer.Open().IsSuccess());
        BOOST_REQUIRE(client->Start().IsSuccess());
        auto target = client->ResolveTarget(address);
        BOOST_REQUIRE(target);

        auto send = [&](Client::ClientServerRequestMessageUPtr message)
        {
            message->Headers.Replace(FabricActivityHeader(ActivityId(Guid::NewGuid())));
            message->Headers.Replace(TimeoutHeader(timeout));
            message->Headers.Replace(*ClientProtocolVersionHeader::CurrentVersionHeader);
            auto request = Wait([&](AsyncCallback const & callback) {
                return requests.BeginRequest(message->GetTcpMessage(), target, timeout, callback, root->CreateAsyncOperationRoot());
            });
            MessageUPtr reply;
            BOOST_REQUIRE(requests.EndRequest(request, reply).IsSuccess());
            BOOST_REQUIRE(reply);
            return reply;
        };

        auto reply = send(NamingTcpMessage::GetGatewayPingRequest());
        ClientProtocolVersionHeader version;
        BOOST_REQUIRE(reply->Headers.TryReadFirst(version) && version.IsPingReplyBodySupported());
        PingReplyMessageBody body;
        BOOST_REQUIRE(reply->GetBody(body));
        auto gateway = body.TakeDescription();
        BOOST_CHECK(gateway.Address == address);
        BOOST_CHECK(gateway.NodeInstance == instance);
        BOOST_CHECK(gateway.NodeName == name);

        // Unlike ping, NameExists must cross the gateway's IPC channel.
        NamingUri const uri(L"/GatewayTest");
        BOOST_REQUIRE(ipc.RegisterMessageHandler(
            Actor::NamingGateway,
            [uri](MessageUPtr & message, TimeSpan, AsyncCallback const & callback, AsyncOperationSPtr const & parent)
            {
                NamingUri received;
                bool valid = message->Action == *NamingTcpMessage::NameExistsAction &&
                    message->GetBody(received) && received == uri;
                return AsyncOperation::CreateAndStart<CompletedAsyncOperation>(
                    valid ? ErrorCodeValue::ServiceTooBusy : ErrorCodeValue::InvalidMessage, callback, parent);
            },
            [](AsyncOperationSPtr const & operation, MessageUPtr &) { return CompletedAsyncOperation::End(operation); }));
        auto failure = send(NamingTcpMessage::GetNameExists(std::make_unique<NamingUriMessageBody>(uri)));
        BOOST_REQUIRE(failure->Action == *NamingTcpMessage::ClientOperationFailureAction);
        Naming::ClientOperationFailureMessageBody failureBody;
        BOOST_REQUIRE(failure->GetBody(failureBody));
        BOOST_CHECK(failureBody.TakeError().IsError(ErrorCodeValue::ServiceTooBusy));
        BOOST_REQUIRE(ipc.UnregisterMessageHandler(Actor::NamingGateway));

        auto close = Wait([&](AsyncCallback const & callback) {
            return manager->BeginDeactivateGateway(timeout, callback, root->CreateAsyncOperationRoot());
        });
        BOOST_REQUIRE(manager->EndDeactivateGateway(close).IsSuccess());
        BOOST_REQUIRE(ipc.Close().IsSuccess());
    }
}
