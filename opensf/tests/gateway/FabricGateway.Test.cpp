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
#include "Naming/GatewayClientTypes.h"
#include "Naming/MessageTypes.h"
#include "client/FabricClientTypes.h"
#include "systemservices/ServiceDirectMessagingAgentMessage.h"
#include "Transport/TransportSecurity.h"
#include "../transport/TcpCertificateFixture.h"

import std;
import boost.ut;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.ktl.scope_exit;
import opensf.os.environment;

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

    class GatewayClient
    {
    public:
        GatewayClient(ComponentRoot & root, std::wstring const & address, SecuritySettings const * security = nullptr)
            : root_(root), client_(DatagramTransportFactory::CreateTcpClient()), requests_(root, client_),
              demuxer_(root, client_)
        {
            if (security) expect(client_->SetSecurity(*security).IsSuccess()) << fatal;
            requests_.Open();
            demuxer_.SetReplyHandler(requests_);
            expect(demuxer_.Open().IsSuccess()) << fatal;
            expect(client_->Start().IsSuccess()) << fatal;
            target_ = client_->ResolveTarget(address);
            expect(target_ != nullptr) << fatal;
        }

        ~GatewayClient()
        {
            client_->Stop();
            demuxer_.Abort();
            requests_.Close();
        }

        MessageUPtr Send(Client::ClientServerRequestMessageUPtr message)
        {
            auto const timeout = TimeSpan::FromSeconds(10);
            message->Headers.Replace(FabricActivityHeader(ActivityId(Guid::NewGuid())));
            message->Headers.Replace(TimeoutHeader(timeout));
            message->Headers.Replace(*ClientProtocolVersionHeader::CurrentVersionHeader);
            auto request = Wait([&](AsyncCallback const & callback) {
                return requests_.BeginRequest(message->GetTcpMessage(), target_, timeout, callback, root_.CreateAsyncOperationRoot());
            });
            MessageUPtr reply;
            auto error = requests_.EndRequest(request, reply);
            expect(error.IsSuccess()) << formatString("Gateway request failed: {0}", error) << fatal;
            expect(reply != nullptr) << fatal;
            return reply;
        }

    private:
        ComponentRoot & root_;
        IDatagramTransportSPtr client_;
        RequestReply requests_;
        Demuxer demuxer_;
        ISendTarget::SPtr target_;
    };

    static ErrorCode Failure(MessageUPtr const & reply)
    {
        expect(reply->Action == *NamingTcpMessage::ClientOperationFailureAction) << fatal;
        Naming::ClientOperationFailureMessageBody failure;
        expect(reply->GetBody(failure)) << fatal;
        return failure.TakeError();
    }

    static void ConfigureSsc(std::wstring value)
    {
        auto settings = std::make_shared<ConfigSettingsConfigStore>(ConfigSettings());
        ConfigParameter parameter;
        parameter.Name = L"UseSscTls";
        parameter.Value = std::move(value);
        settings->Set(L"FabricGateway", std::move(parameter));
        Config::SetConfigStore(settings);
    }

    struct NativeClient
    {
        Api::IClientSettingsPtr settings;
        Api::IPropertyManagementClientPtr names;
        std::shared_ptr<Client::ClientServerTcpTransport> tcp;

        NativeClient(std::wstring const & address, std::optional<bool> useSscTls)
        {
            Api::IClientFactoryPtr factory;
            auto endpoint = address.c_str();
            auto error = useSscTls ? Client::ClientFactory::CreateClientFactory({address}, factory, *useSscTls)
                                   : Client::ClientFactory::CreateClientFactory(1, &endpoint, factory);
            expect(error.IsSuccess()) << fatal;
            expect(factory->CreateSettingsClient(settings).IsSuccess()) << fatal;
            expect(factory->CreatePropertyManagementClient(names).IsSuccess()) << fatal;
            auto client = dynamic_cast<Client::FabricClientImpl *>(settings.get());
            expect(client != nullptr) << fatal;
            tcp = std::dynamic_pointer_cast<Client::ClientServerTcpTransport>(client->Connection->Transport);
            expect(tcp != nullptr) << fatal;
        }

        ErrorCode Read()
        {
            auto operation = Wait([&](AsyncCallback const & callback) {
                return names->BeginNameExists(NamingUri(L"/GatewayTest"), TimeSpan::FromSeconds(6), callback, nullptr);
            });
            bool found = false;
            auto error = names->EndNameExists(operation, found);
            if (error.IsSuccess()) expect(found) << fatal;
            return error;
        }

        ErrorCode Create()
        {
            auto operation = Wait([&](AsyncCallback const & callback) {
                return names->BeginCreateName(NamingUri(L"/GatewayTest"), TimeSpan::FromSeconds(6), callback, nullptr);
            });
            return names->EndCreateName(operation);
        }
    };

    static void CheckNativeClient(Naming::EntreeServiceToProxyIpcChannel & ipc,
        TransportSecurity const & server, std::wstring const & address, opensf::tests::tcp_identities const & certs,
        std::wstring const & listener, std::wstring const & caller, std::wstring const & replacement)
    {
        auto forwarded = std::make_shared<std::atomic_uint>(0);
        expect(ipc.RegisterMessageHandler(Actor::NamingGateway,
            [forwarded](MessageUPtr & message, TimeSpan, AsyncCallback const & callback, AsyncOperationSPtr const & parent)
            {
                ++*forwarded;
                NamingUri name;
                auto result = ErrorCodeValue::InvalidMessage;
                if (message->GetBody(name) && name == NamingUri(L"/GatewayTest"))
                {
                    if (message->Action == *NamingTcpMessage::NameExistsAction) result = ErrorCodeValue::Success;
                    if (message->Action == *NamingTcpMessage::CreateNameAction) result = ErrorCodeValue::NameAlreadyExists;
                }
                return AsyncOperation::CreateAndStart<CompletedAsyncOperation>(result, callback, parent);
            },
            [](AsyncOperationSPtr const & operation, MessageUPtr & reply)
            {
                auto error = CompletedAsyncOperation::End(operation);
                if (error.IsSuccess())
                    reply = Naming::NamingMessage::GetNameExistsReply({true, Naming::UserServiceState::None});
                return error;
            })) << fatal;

        NativeClient client(address, true);
        expect(client.settings->SetSecurity(certs.settings(caller, caller)).IsSuccess()) << fatal;
        auto rejected = client.Read();
        expect(rejected.IsError(ErrorCodeValue::ServerAuthenticationFailed))
            << formatString("Wrong server pin: {0}", rejected) << fatal;
        expect(client.tcp->Test_GetSecurity()->SscHandshakeCount() == 0u);
        expect(forwarded->load() == 0u);

        expect(client.settings->SetSecurity(certs.settings(caller, listener)).IsSuccess()) << fatal;
        auto read = client.Read();
        expect(read.IsSuccess()) << formatString("NameExists: {0}", read) << fatal;
        expect(client.Create().IsError(ErrorCodeValue::AccessDenied)) << fatal;
        expect(forwarded->load() == 1u);
        auto initial = client.tcp->Test_GetSecurity();
        expect(initial->SscHandshakeCount() == 1u && server.SscHandshakeCount() == 1u);
        expect(client.settings->SetSecurity(SecuritySettings()).IsError(ErrorCodeValue::InvalidCredentials));
        expect(client.tcp->Test_GetSecurity() == initial);

        NativeClient legacy(address, false);
        expect(legacy.settings->SetSecurity(certs.settings(caller, listener)).IsSuccess()) << fatal;
        expect(legacy.Read().IsSuccess()) << fatal;
        expect(!legacy.tcp->Test_GetSecurity()->UsesSscTls());

        auto & config = SecurityConfig::GetConfig();
        auto savedDelay = config.MaxSessionRefreshDelay;
        config.MaxSessionRefreshDelay = TimeSpan::Zero;
        ktl::ScopeExit restoreDelay([&] { config.MaxSessionRefreshDelay = savedDelay; });
        expect(client.settings->SetSecurity(certs.settings(replacement, listener)).IsSuccess()) << fatal;
        auto updated = client.tcp->Test_GetSecurity();
        expect(updated != initial && updated->UsesSscTls()) << fatal;
        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(8);
        while (!updated->SscHandshakeCount() && std::chrono::steady_clock::now() < deadline)
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        expect(updated->SscHandshakeCount() == 1u) << fatal;
        expect(client.Create().IsError(ErrorCodeValue::NameAlreadyExists)) << fatal;
        expect(forwarded->load() == 3u);
        expect(server.SscHandshakeCount() == 3u);
        expect(ipc.UnregisterMessageHandler(Actor::NamingGateway)) << fatal;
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
        ktl::ScopeExit restoreConfig([&] { Config::SetConfigStore(savedStore); });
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
        ktl::ScopeExit abortIpc([&] { ipc.Abort(); });

        auto manager = Naming::TestGatewayManager::CreateGatewayManager(config, *root);
        auto open = Wait([&](AsyncCallback const & callback) {
            return manager->BeginActivateGateway(ipc.TransportListenAddress, timeout, callback, root->CreateAsyncOperationRoot());
        });
        auto error = manager->EndActivateGateway(open);
        expect(error.IsSuccess()) << formatString("Gateway open failed: {0}", error) << fatal;
        ktl::ScopeExit abortGateway([&] { manager->AbortGateway(); });

        GatewayClient client(*root, address);
        auto reply = client.Send(NamingTcpMessage::GetGatewayPingRequest());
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
        auto failure = client.Send(NamingTcpMessage::GetNameExists(std::make_unique<NamingUriMessageBody>(uri)));
        expect(Failure(failure).IsError(ErrorCodeValue::ServiceTooBusy));
        expect(ipc.UnregisterMessageHandler(Actor::NamingGateway)) << fatal;

        auto close = Wait([&](AsyncCallback const & callback) {
            return manager->BeginDeactivateGateway(timeout, callback, root->CreateAsyncOperationRoot());
        });
        expect(manager->EndDeactivateGateway(close).IsSuccess()) << fatal;
        expect(ipc.Close().IsSuccess()) << fatal;
    };

    "RejectInvalidSscSettingBeforeConnectingToNaming"_test = []
    {
        auto savedStore = Config::Test_DefaultConfigStore();
        ktl::ScopeExit restoreConfig([&] { Config::SetConfigStore(savedStore); });
        ConfigureSsc(L"invalid");
        FabricGateway::GatewaySPtr gateway;
        expect(FabricGateway::Gateway::Create(
            std::make_shared<FabricNodeConfig>(), L"127.0.0.1:0", gateway).IsSuccess()) << fatal;
        auto open = Wait([&](AsyncCallback const & callback) {
            return gateway->BeginOpen(TimeSpan::FromSeconds(10), callback);
        });
        expect(open->CompletedSynchronously);
        expect(gateway->EndOpen(open).IsError(ErrorCodeValue::InvalidConfiguration));
    };

    "SscGatewayRejectsUnsecuredConfiguration"_test = []
    {
        auto savedStore = Config::Test_DefaultConfigStore();
        ktl::ScopeExit restoreConfig([&] { Config::SetConfigStore(savedStore); });
        ConfigureSsc(L"true");
        auto root = std::make_shared<ComponentRoot>();
        Federation::NodeInstance const instance(Federation::NodeId::MinNodeId, 44);
        Naming::GatewayEventSource events;
        Naming::EntreeServiceToProxyIpcChannel ipc(*root, L"127.0.0.1:0", instance, L"NoTls", events);
        expect(ipc.Open().IsSuccess()) << fatal;
        ktl::ScopeExit abortIpc([&] { ipc.Abort(); });
        auto config = std::make_shared<FabricNodeConfig>();
        config->ClientConnectionAddress = L"127.0.0.1:0";
        FabricGateway::GatewaySPtr gateway;
        expect(FabricGateway::Gateway::Create(config, ipc.TransportListenAddress, gateway).IsSuccess()) << fatal;
        auto open = Wait([&](AsyncCallback const & callback) {
            return gateway->BeginOpen(TimeSpan::FromSeconds(10), callback);
        });
        expect(gateway->EndOpen(open).IsError(ErrorCodeValue::InvalidCredentials)) << fatal;
        expect(ipc.Close().IsSuccess()) << fatal;
    };

    "SscFabricClientRequiresCredentialsBeforeOpening"_test = []
    {
        NativeClient client(L"127.0.0.1:0", true);
        expect(client.settings->SetSecurity(SecuritySettings()).IsError(ErrorCodeValue::InvalidCredentials));
        expect(client.Read().IsError(ErrorCodeValue::InvalidCredentials));
    };

    "ExternalClientReadsBackendAtCreationNotWhenSettingCredentials"_test = []
    {
        namespace os = opensf::os;
        std::string const key = "OPENSF_FABRIC_CLIENT_USE_SSC_TLS";
        auto previous = os::getenv(key);
        ktl::ScopeExit restoreEnvironment([&] { expect(!(previous ? os::setenv(key, *previous) : os::unsetenv(key))); });
        auto address = L"127.0.0.1:19000";
        expect(!os::setenv(key, "true")) << fatal;
        NativeClient secure(address, std::nullopt);
        expect(!os::setenv(key, "false")) << fatal;
        NativeClient legacy(address, std::nullopt);
        expect(!os::setenv(key, "invalid")) << fatal;
        Api::IClientFactoryPtr invalid;
        expect(Client::ClientFactory::CreateClientFactory(1, &address, invalid).IsError(ErrorCodeValue::InvalidConfiguration));

        opensf::tests::tcp_identities certs;
        auto pin = certs.add("client.pem");
        expect(secure.settings->SetSecurity(certs.settings(pin, pin)).IsSuccess()) << fatal;
        expect(legacy.settings->SetSecurity(certs.settings(pin, pin)).IsSuccess()) << fatal;
        expect(secure.tcp->Test_GetSecurity()->UsesSscTls());
        expect(!legacy.tcp->Test_GetSecurity()->UsesSscTls());
    };

    auto runGateway = [](bool nativeClient)
    {
        auto const timeout = TimeSpan::FromSeconds(10);
        auto savedStore = Config::Test_DefaultConfigStore();
        auto & security = SecurityConfig::GetConfig();
        auto savedType = security.ServerAuthCredentialType;
        auto savedRoles = security.ClientRoleEnabled;
        auto savedClients = security.ClientCertThumbprints;
        auto savedAdmins = security.AdminClientCertThumbprints;
        ktl::ScopeExit restoreConfig([&]
        {
            security.ServerAuthCredentialType = savedType;
            security.ClientRoleEnabled = savedRoles;
            security.ClientCertThumbprints = savedClients;
            security.AdminClientCertThumbprints = savedAdmins;
            Config::SetConfigStore(savedStore);
        });
        ConfigureSsc(L"true");
        opensf::tests::tcp_identities certs;
        auto listener = certs.add("gateway.pem");
        auto caller = certs.add("client.pem");
        auto replacement = nativeClient ? certs.add("replacement.pem", 2050) : L"";
        security.ServerAuthCredentialType = L"X509";
        security.ClientRoleEnabled = true;
        security.ClientCertThumbprints = caller;
        security.AdminClientCertThumbprints = replacement;

        auto config = std::make_shared<FabricNodeConfig>();
        std::uint16_t port;
        TestPortHelper::GetPorts(1, port);
        auto address = wformatString("127.0.0.1:{0}", port);
        config->ClientConnectionAddress = address;
        config->ServerAuthX509StoreName = StringUtility::Utf8ToUtf16(certs.store.directory.native());
        config->ServerAuthX509FindValue = listener;
        auto root = std::make_shared<ComponentRoot>();
        Federation::NodeInstance const instance(Federation::NodeId::MinNodeId, 43);
        Naming::GatewayEventSource events;
        Naming::EntreeServiceToProxyIpcChannel ipc(*root, L"127.0.0.1:0", instance, L"SscGateway", events);
        expect(ipc.Open().IsSuccess()) << fatal;
        ktl::ScopeExit abortIpc([&] { ipc.Abort(); });
        FabricGateway::GatewaySPtr gateway;
        expect(FabricGateway::Gateway::Create(config, ipc.TransportListenAddress, gateway).IsSuccess()) << fatal;
        auto open = Wait([&](AsyncCallback const & callback) { return gateway->BeginOpen(timeout, callback); });
        auto error = gateway->EndOpen(open);
        expect(error.IsSuccess()) << formatString("SSC gateway open failed: {0}", error) << fatal;
        ktl::ScopeExit abortGateway([&] { gateway->Abort(); });
        auto initial = gateway->Test_GetClientSecurity();
        expect(initial->UsesSscTls() && initial->Settings().IsClientRoleInEffect()) << fatal;
        auto closeGateway = [&]
        {
            auto close = Wait([&](AsyncCallback const & callback) { return gateway->BeginClose(timeout, callback); });
            expect(gateway->EndClose(close).IsSuccess()) << fatal;
            expect(ipc.Close().IsSuccess()) << fatal;
        };
        if (nativeClient)
        {
            CheckNativeClient(ipc, *initial, address, certs, listener, caller, replacement);
            closeGateway();
            return;
        }

        auto forwarded = std::make_shared<std::atomic_uint>(0);
        expect(ipc.RegisterMessageHandler(Actor::NamingGateway,
            [forwarded](MessageUPtr & message, TimeSpan, AsyncCallback const & callback, AsyncOperationSPtr const & parent)
            {
                ++*forwarded;
                bool valid = message->Action == *NamingTcpMessage::NameExistsAction ||
                    message->Action == *NamingTcpMessage::CreateNameAction;
                return AsyncOperation::CreateAndStart<CompletedAsyncOperation>(
                    valid ? ErrorCodeValue::ServiceTooBusy : ErrorCodeValue::InvalidMessage, callback, parent);
            },
            [](AsyncOperationSPtr const & operation, MessageUPtr &) { return CompletedAsyncOperation::End(operation); })) << fatal;

        NamingUri const uri(L"/GatewayTest");
        auto credentials = certs.settings(caller, listener);
        auto create = [&] { return NamingTcpMessage::GetNameCreate(std::make_unique<NamingUriMessageBody>(uri)); };
        {
            GatewayClient user(*root, address, &credentials);
            auto read = user.Send(NamingTcpMessage::GetNameExists(std::make_unique<NamingUriMessageBody>(uri)));
            expect(Failure(read).IsError(ErrorCodeValue::ServiceTooBusy)) << fatal;
            expect(Failure(user.Send(create())).IsError(ErrorCodeValue::AccessDenied)) << fatal;
            expect(forwarded->load() == 1u);
            expect(initial->SscHandshakeCount() == 1u);
        }

        security.AdminClientCertThumbprintsEntry.Test_SetValue(caller);
        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (gateway->Test_GetClientSecurity() == initial && std::chrono::steady_clock::now() < deadline)
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        auto updated = gateway->Test_GetClientSecurity();
        expect(updated != initial && updated->UsesSscTls()) << fatal;
        {
            GatewayClient admin(*root, address, &credentials);
            expect(Failure(admin.Send(create())).IsError(ErrorCodeValue::ServiceTooBusy)) << fatal;
            expect(forwarded->load() == 2u);
            expect(updated->SscHandshakeCount() == 1u);
        }
        expect(ipc.UnregisterMessageHandler(Actor::NamingGateway)) << fatal;
        closeGateway();
    };
    "SscGatewayEnforcesCertificateRolesAcrossSecurityUpdates"_test = [runGateway] { runGateway(false); };
    "SscFabricClientAuthenticatesAndReplacesCredentials"_test = [runGateway] { runGateway(true); };
}
