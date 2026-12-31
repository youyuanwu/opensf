#include "Common/ConfigSettings.h"
#include <cstdint>
#include "Common/ConfigSettingsConfigStore.h"
#include "Common/CompletedAsyncOperation.h"
#include "Common/FabricNodeConfig.h"
#include "Common/TestPortHelper.h"
#include "Common/WaitHandle.h"
#include "FabricGateway/FabricGateway.h"
#include "Naming/GatewayProxyTypes.h"
#include "client/ClientServerTransport/QueryMessageTypes.h"
#include "Naming/BroadcastRequestEntry.h"
#include "Naming/GatewayEventSource.h"
#include "Naming/EntreeServiceIpcChannelBase.h"
#include "Naming/EntreeServiceToProxyIpcChannel.h"
#include "Naming/IGatewayManager.h"
#include "Naming/TestGatewayManager.h"
#include "systemservices/ServiceDirectMessagingAgentMessage.h"

import std;
import boost.ut;
import opensf.common.tracing;

namespace FabricGatewayTests
{
    using boost::ut::expect;
    using boost::ut::fatal;
    using namespace Common;
    using namespace ClientServerTransport;
    using namespace Transport;

    static AsyncOperationSPtr Wait(auto begin)
    {
        auto done = std::make_shared<ManualResetEvent>();
        auto operation = begin([done](AsyncOperationSPtr const &) { done->Set(); });
        expect(done->WaitOne(TimeSpan::FromSeconds(15))) << fatal;
        return operation;
    }
}

int main()
{
    using namespace boost::ut;
    using namespace FabricGatewayTests;

    "DirectMessagingFailurePreservesErrorAndOptionalActivity"_test = []
    {
        using SystemServices::ServiceDirectMessagingAgentMessage;
        ErrorCode const error(ErrorCodeValue::ServiceTooBusy, L"Busy \U0001F680");
        for (auto const & activity : {ActivityId::Empty, ActivityId(Guid::NewGuid())})
        {
            auto reply = ServiceDirectMessagingAgentMessage::CreateFailureMessage(error, activity);
            expect(reply->Actor == Actor::DirectMessagingAgent);
            FabricActivityHeader header;
            expect(reply->Headers.TryReadFirst(header) == !activity.IsEmpty) << fatal;
            if (!activity.IsEmpty) expect(header.ActivityId == activity);

            auto restored = ServiceDirectMessagingAgentMessage::UnwrapServiceReply(*reply);
            expect(restored.IsError(ErrorCodeValue::ServiceTooBusy));
            expect(restored.Message == error.Message);
        }
    };

    "RejectHttpBeforeConnectingToNaming"_test = []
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
            expect(FabricGateway::Gateway::Create(
                std::make_shared<FabricNodeConfig>(), L"127.0.0.1:0", gateway).IsSuccess()) << fatal;
            ErrorCode failure;
            gateway->RegisterFailedEvent([&failure](ErrorCode const & error) { failure = error; });
            auto operation = Wait([&](AsyncCallback const & callback) {
                return gateway->BeginOpen(TimeSpan::FromSeconds(10), callback);
            });
            expect(operation->CompletedSynchronously);
            expect(gateway->EndOpen(operation).IsError(ErrorCodeValue::NotImplemented));
            expect(failure.IsError(ErrorCodeValue::NotImplemented));
        }
    };

    "InProcessGatewayTcpRequests"_test = []
    {
        auto const timeout = TimeSpan::FromSeconds(10);
        auto root = std::make_shared<ComponentRoot>();
        auto config = std::make_shared<FabricNodeConfig>();
        std::uint16_t port;
        TestPortHelper::GetPorts(1, port);
        auto const address = wformatString("127.0.0.1:{0}", port);
        config->ClientConnectionAddress = address;

        Federation::NodeInstance const instance(Federation::NodeId::MinNodeId, 42);
        std::wstring const name = L"Node-\U0001F680";
        Naming::GatewayEventSource events;
        Naming::EntreeServiceToProxyIpcChannel ipc(*root, L"127.0.0.1:0", instance, name, events);
        expect(ipc.Open().IsSuccess()) << fatal;
        KFinally([&] { ipc.Abort(); });

        auto manager = Naming::TestGatewayManager::CreateGatewayManager(config, *root);
        auto open = Wait([&](AsyncCallback const & callback) {
            return manager->BeginActivateGateway(ipc.TransportListenAddress, timeout, callback, root->CreateAsyncOperationRoot());
        });
        auto error = manager->EndActivateGateway(open);
        expect(error.IsSuccess()) << formatString("Gateway open failed: {0}", error) << fatal;
        KFinally([&] { manager->AbortGateway(); });

        auto client = DatagramTransportFactory::CreateTcpClient();
        RequestReply requests(*root, client);
        Demuxer demuxer(*root, client);
        requests.Open();
        demuxer.SetReplyHandler(requests);
        KFinally([&] { client->Stop(); demuxer.Abort(); requests.Close(); });
        expect(demuxer.Open().IsSuccess()) << fatal;
        expect(client->Start().IsSuccess()) << fatal;
        auto target = client->ResolveTarget(address);
        expect(target != nullptr) << fatal;

        auto send = [&](Client::ClientServerRequestMessageUPtr message)
        {
            message->Headers.Replace(FabricActivityHeader(ActivityId(Guid::NewGuid())));
            message->Headers.Replace(TimeoutHeader(timeout));
            message->Headers.Replace(*ClientProtocolVersionHeader::CurrentVersionHeader);
            auto request = Wait([&](AsyncCallback const & callback) {
                return requests.BeginRequest(message->GetTcpMessage(), target, timeout, callback, root->CreateAsyncOperationRoot());
            });
            MessageUPtr reply;
            expect(requests.EndRequest(request, reply).IsSuccess()) << fatal;
            expect(reply != nullptr) << fatal;
            return reply;
        };

        auto reply = send(NamingTcpMessage::GetGatewayPingRequest());
        ClientProtocolVersionHeader version;
        expect(reply->Headers.TryReadFirst(version) && version.IsPingReplyBodySupported()) << fatal;
        PingReplyMessageBody body;
        expect(reply->GetBody(body)) << fatal;
        auto gateway = body.TakeDescription();
        expect(gateway.Address == address);
        expect(gateway.NodeInstance == instance);
        expect(gateway.NodeName == name);

        // Unlike ping, NameExists must cross the gateway's IPC channel.
        NamingUri const uri(L"/GatewayTest");
        expect(ipc.RegisterMessageHandler(
            Actor::NamingGateway,
            [uri](MessageUPtr & message, TimeSpan, AsyncCallback const & callback, AsyncOperationSPtr const & parent)
            {
                NamingUri received;
                bool valid = message->Action == *NamingTcpMessage::NameExistsAction &&
                    message->GetBody(received) && received == uri;
                return AsyncOperation::CreateAndStart<CompletedAsyncOperation>(
                    valid ? ErrorCodeValue::ServiceTooBusy : ErrorCodeValue::InvalidMessage, callback, parent);
            },
            [](AsyncOperationSPtr const & operation, MessageUPtr &) { return CompletedAsyncOperation::End(operation); })) << fatal;
        auto failure = send(NamingTcpMessage::GetNameExists(std::make_unique<NamingUriMessageBody>(uri)));
        expect(failure->Action == *NamingTcpMessage::ClientOperationFailureAction) << fatal;
        Naming::ClientOperationFailureMessageBody failureBody;
        expect(failure->GetBody(failureBody)) << fatal;
        expect(failureBody.TakeError().IsError(ErrorCodeValue::ServiceTooBusy));
        expect(ipc.UnregisterMessageHandler(Actor::NamingGateway)) << fatal;

        auto close = Wait([&](AsyncCallback const & callback) {
            return manager->BeginDeactivateGateway(timeout, callback, root->CreateAsyncOperationRoot());
        });
        expect(manager->EndDeactivateGateway(close).IsSuccess()) << fatal;
        expect(ipc.Close().IsSuccess()) << fatal;
    };
}
