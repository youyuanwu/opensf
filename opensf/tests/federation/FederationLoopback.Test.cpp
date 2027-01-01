#include "Federation/SiteNodeImports.h"
#include "Federation/FederationConfig.h"
#include "Federation/SiteNodeHelper.h"

import std;
import boost.ut;

namespace FederationUnitTests
{
    using boost::ut::expect;
    using boost::ut::fatal;
    using namespace Common;
    using namespace Federation;
    using namespace Transport;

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

    "JoinLeaseAndRouteRequest"_test = []
    {
        auto const host = SiteNodeHelper::GetLoopbackAddress();
        auto const port = SiteNodeHelper::GetFederationPort();
        auto const seedId = NodeId::MinNodeId;
        SiteNodeHelper::DeleteTicketFile(seedId);
        auto deleteTicket = OnScopeExit([&] { SiteNodeHelper::DeleteTicketFile(seedId); });

        VoteConfig votes;
        votes.push_back(VoteEntryConfig(seedId, Federation::Constants::SeedNodeVoteType, SiteNodeHelper::BuildAddress(host, port)));
        FederationConfig::GetConfig().Votes = votes;

        auto seed = SiteNodeHelper::CreateSiteNode(seedId, host, port);
        auto peer = SiteNodeHelper::CreateSiteNode(NodeId(LargeInteger(0, 1)));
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
}
