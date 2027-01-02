#include "Federation/SiteNodeImports.h"
#include "Federation/FederationConfig.h"
#include "Federation/SiteNodeHelper.h"
#include "Common/ConfigSettingsConfigStore.h"
#include "Transport/TransportSecurity.h"

import std;
import boost.ut;
import opensf.tests.transport.certificates;

namespace FederationUnitTests
{
    using boost::ut::expect;
    using boost::ut::fatal;
    using namespace Common;
    using namespace Federation;
    using namespace Transport;

    TransportSecuritySPtr LeaseSecurity(HANDLE application);

    template <typename Begin>
    static AsyncOperationSPtr WaitForCompletion(Begin begin)
    {
        auto done = std::make_shared<ManualResetEvent>(false);
        auto operation = begin([done](AsyncOperationSPtr const &) { done->Set(); });
        expect(done->WaitOne(TimeSpan::FromSeconds(20))) << fatal;
        return operation;
    }
}

int main()
{
    using namespace boost::ut;
    using namespace FederationUnitTests;

    auto runRing = [](SecuritySettings const & seedSettings, SecuritySettings const & peerSettings,
                      std::function<void(SiteNode &, SiteNode &)> const & onJoined)
    {
        auto const host = SiteNodeHelper::GetLoopbackAddress();
        auto const port = SiteNodeHelper::GetFederationPort();
        auto const seedId = NodeId::MinNodeId;
        SiteNodeHelper::DeleteTicketFile(seedId);
        auto deleteTicket = OnScopeExit([&] { SiteNodeHelper::DeleteTicketFile(seedId); });

        VoteConfig votes;
        votes.push_back(VoteEntryConfig(seedId, Federation::Constants::SeedNodeVoteType, SiteNodeHelper::BuildAddress(host, port)));
        FederationConfig::GetConfig().Votes = votes;

        auto create = [&](NodeId id, std::wstring const & nodePort, SecuritySettings const & settings) {
            NodeConfig config(id, SiteNodeHelper::BuildAddress(host, nodePort),
                SiteNodeHelper::BuildAddress(host, SiteNodeHelper::GetLeaseAgentPort()), SiteNodeHelper::GetWorkingDir());
            return SiteNode::Create(config, *FabricCodeVersion::Default, nullptr, Uri(), settings);
        };
        auto seed = create(seedId, port, seedSettings);
        auto peer = create(NodeId(LargeInteger(0, 1)), SiteNodeHelper::GetFederationPort(), peerSettings);
        auto const timeout = TimeSpan::FromSeconds(15);
        auto abortNodes = OnScopeExit([&] { peer->Abort(); seed->Abort(); });
        for (auto const & node : {seed, peer})
        {
            auto open = WaitForCompletion([&](AsyncCallback const & callback) {
                return node->BeginOpen(timeout, callback);
            });
            expect(node->EndOpen(open).IsSuccess()) << fatal;
            expect(node->IsRouting) << fatal;
        }

        auto const leaseHandle = peer->GetLeaseAgent().LeaseHandle;
        std::int32_t ttl = 0;
        std::int64_t kernelTime = 0;
        expect(LeaseWrapper::LeaseAgent::GetLeasingApplicationExpirationTime(leaseHandle, ttl, kernelTime)) << fatal;
        expect(ttl > 0 && kernelTime > 0) << fatal;

        StopwatchTime monitor, subject;
        expect(peer->GetLeaseAgent().GetRemoteLeaseExpirationTime(seed->Instance.ToString(), monitor, subject)) << fatal;
        expect(monitor > Stopwatch::Now()) << fatal;
        expect(subject > Stopwatch::Now()) << fatal;

        onJoined(*seed, *peer);

        for (auto const & node : {seed, peer})
        {
            node->RegisterMessageHandler(Actor::GenericTestActor,
                [](MessageUPtr &, OneWayReceiverContextUPtr & context) { context->Accept(); },
                [](MessageUPtr & request, RequestReceiverContextUPtr & context)
                {
                    auto reply = std::make_unique<Message>(context->FromInstance);
                    reply->Headers.Add(ActionHeader(request->Action + L"Reply"));
                    context->Reply(std::move(reply));
                }, false);
        }

        auto makeMessage = [] {
            auto message = std::make_unique<Message>();
            message->Headers.Add(ActorHeader(Actor::GenericTestActor));
            message->Headers.Add(ActionHeader(L"Loopback"));
            return message;
        };
        auto route = WaitForCompletion([&](AsyncCallback const & callback) {
            return seed->BeginRouteRequest(makeMessage(), peer->Id, peer->Instance.InstanceId,
                true, timeout, callback, seed->CreateAsyncOperationRoot());
        });
        MessageUPtr reply;
        expect(seed->EndRouteRequest(route, reply).IsSuccess()) << fatal;
        expect(reply && reply->Action == L"LoopbackReply") << fatal;
        NodeInstance sender;
        expect(reply->GetBody(sender)) << fatal;
        expect(sender == seed->Instance) << fatal;

        auto oneWay = WaitForCompletion([&](AsyncCallback const & callback) {
            return seed->BeginRoute(makeMessage(), peer->Id, peer->Instance.InstanceId,
                true, timeout, callback, seed->CreateAsyncOperationRoot());
        });
        expect(seed->EndRoute(oneWay).IsSuccess()) << fatal;

        auto broadcast = WaitForCompletion([&](AsyncCallback const & callback) {
            return seed->BeginBroadcast(makeMessage(), false, callback, seed->CreateAsyncOperationRoot());
        });
        expect(seed->EndBroadcast(broadcast).IsSuccess()) << fatal;

        std::vector<NodeInstance> targets{seed->Instance, peer->Instance};
        auto multicast = WaitForCompletion([&](AsyncCallback const & callback) {
            return seed->BeginMulticast(makeMessage(), targets, TimeSpan::FromSeconds(2),
                timeout, callback, seed->CreateAsyncOperationRoot());
        });
        std::vector<NodeInstance> failed, pending;
        expect(seed->EndMulticast(multicast, failed, pending).IsSuccess()) << fatal;
        expect(failed.empty() && pending.empty()) << fatal;

        {
            auto replies = seed->BroadcastRequest(makeMessage());
            expect(replies != nullptr) << fatal;
            auto closeReplies = OnScopeExit([&] { replies->Close(); });
            std::set<NodeInstance> senders;
            for (;;)
            {
                auto receive = WaitForCompletion([&](AsyncCallback const & callback) {
                    return replies->BeginReceive(timeout, callback, seed->CreateAsyncOperationRoot());
                });
                MessageUPtr response;
                expect(replies->EndReceive(receive, response, sender).IsSuccess()) << fatal;
                if (!response) { break; }
                expect(response->Action == L"LoopbackReply") << fatal;
                senders.insert(sender);
            }
            expect(senders == std::set<NodeInstance>(targets.begin(), targets.end())) << fatal;
        }

        for (auto const & node : {peer, seed})
        {
            expect(node->UnRegisterMessageHandler(Actor::GenericTestActor)) << fatal;
            auto close = WaitForCompletion([&](AsyncCallback const & callback) {
                return node->BeginClose(timeout, callback);
            });
            expect(node->EndClose(close).IsSuccess()) << fatal;
        }

        auto const previousTTL = ttl;
        auto const previousTime = kernelTime;
        expect(!LeaseWrapper::LeaseAgent::GetLeasingApplicationExpirationTime(leaseHandle, ttl, kernelTime));
        expect(ttl == previousTTL && kernelTime == previousTime);
    };

    "JoinLeaseAndRouteRequest"_test = [=]
    {
        runRing({}, {}, [](SiteNode & seed, SiteNode & peer) {
            expect(!seed.Channel->Security()->UsesSscTls() && !peer.Channel->Security()->UsesSscTls());
            auto security = LeaseSecurity(peer.GetLeaseAgent().LeaseHandle);
            expect(security && !security->UsesSscTls()) << fatal;
        });
    };

    "SscJoinRotateAndRouteRequest"_test = [=]
    {
        auto savedStore = Config::Test_DefaultConfigStore();
        auto restore = OnScopeExit([&] { Config::SetConfigStore(savedStore); });
        auto settings = std::make_shared<ConfigSettingsConfigStore>(ConfigSettings());
        Config::SetConfigStore(settings);
        auto configure = [&](std::wstring value, bool encrypted = false) {
            ConfigParameter parameter;
            parameter.Name = L"UseSscTls";
            parameter.Value = std::move(value);
            parameter.IsEncrypted = encrypted;
            settings->Set(L"Lease", ConfigParameter(parameter));
            settings->Set(L"Federation", std::move(parameter));
        };

        auto unsecured = SiteNodeHelper::CreateSiteNode(NodeId(LargeInteger(0, 2)));
        configure(L"invalid");
        expect(unsecured->Initialize(unsecured).IsError(ErrorCodeValue::InvalidConfiguration)) << fatal;
        configure(L"true", true);
        expect(unsecured->Initialize(unsecured).IsError(ErrorCodeValue::InvalidConfiguration)) << fatal;
        configure(L"true");
        expect(unsecured->Initialize(unsecured).IsError(ErrorCodeValue::InvalidCredentials)) << fatal;

        opensf::tests::tcp_identities certs;
        auto seedPin = certs.add("seed.pem");
        auto peerPin = certs.add("peer.pem");
        auto next = certs.add("next.pem");
        runRing(certs.settings(seedPin, peerPin + L"," + next), certs.settings(peerPin, seedPin),
            [&](SiteNode & seed, SiteNode & peer)
        {
            auto seedLease = LeaseSecurity(seed.GetLeaseAgent().LeaseHandle);
            auto peerLease = LeaseSecurity(peer.GetLeaseAgent().LeaseHandle);
            for (auto const & security : {seed.Channel->Security(), peer.Channel->Security(), seedLease, peerLease})
            {
                expect(security && security->UsesSscTls() && security->Settings().IsRemotePeer()) << fatal;
                expect(security->SscHandshakeCount() > 0u) << fatal;
            }

            configure(L"false");
            auto & agent = peer.GetLeaseAgent();
            auto invalid = SecuritySettings();
            invalid.EnablePeerToPeerMode();
            expect(agent.SetSecurity(invalid).IsError(ErrorCodeValue::InvalidCredentials)) << fatal;
            expect(LeaseSecurity(agent.LeaseHandle) == peerLease) << fatal;
            auto seedSettings = certs.settings(seedPin, peerPin + L"," + next);
            seedSettings.EnablePeerToPeerMode();
            expect(seed.GetLeaseAgent().SetSecurity(seedSettings).IsSuccess()) << fatal;
            expect(LeaseSecurity(agent.LeaseHandle) == peerLease) << fatal;
            seedLease = LeaseSecurity(seed.GetLeaseAgent().LeaseHandle);
            expect(seedLease && seedLease->UsesSscTls()) << fatal;
            auto initial = peer.Channel->Security();
            expect(peer.SetSecurity(SecuritySettings()).IsError(ErrorCodeValue::InvalidCredentials)) << fatal;
            expect(peer.Channel->Security() == initial) << fatal;

            // Only the initiating side expires peer-to-peer sessions.
            auto & config = SecurityConfig::GetConfig();
            auto delay = config.MaxSessionRefreshDelay;
            auto restoreDelay = OnScopeExit([&] { config.MaxSessionRefreshDelay = delay; });
            config.MaxSessionRefreshDelay = TimeSpan::Zero;
            auto replacement = certs.settings(next, seedPin);
            expect(peer.SetSecurity(replacement).IsSuccess()) << fatal;
            auto updated = peer.Channel->Security();
            auto updatedLease = LeaseSecurity(agent.LeaseHandle);
            expect(updated != initial && updatedLease != peerLease) << fatal;
            expect(LeaseSecurity(seed.GetLeaseAgent().LeaseHandle) == seedLease) << fatal;
            for (auto const & security : {updated, updatedLease})
            {
                expect(security && security->UsesSscTls() && security->Settings().IsRemotePeer()) << fatal;
                expect(*security->Settings().X509FindValue() == *replacement.X509FindValue()) << fatal;
            }
            auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
            while ((!updated->SscHandshakeCount() || !updatedLease->SscHandshakeCount()) &&
                std::chrono::steady_clock::now() < deadline)
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
            expect(updated->SscHandshakeCount() > 0u && updatedLease->SscHandshakeCount() > 0u) << fatal;

            StopwatchTime monitor, subject;
            auto remote = seed.Instance.ToString();
            expect(agent.GetRemoteLeaseExpirationTime(remote, monitor, subject)) << fatal;
            // Lease TTLs are rounded to milliseconds. Require a real renewal, not rounding jitter.
            auto renewedMonitor = monitor + TimeSpan::FromSeconds(1);
            auto renewedSubject = subject + TimeSpan::FromSeconds(1);
            deadline = std::chrono::steady_clock::now() + std::chrono::seconds(15);
            do
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                if (!agent.GetRemoteLeaseExpirationTime(remote, monitor, subject)) break;
            } while ((monitor < renewedMonitor || subject < renewedSubject) && std::chrono::steady_clock::now() < deadline);
            expect(monitor >= renewedMonitor && subject >= renewedSubject) << fatal;
        });
    };
}
