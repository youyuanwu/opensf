#include "Common/WaitHandle.h"
#include "Federation/SiteNodeTypes.h"
#include "Federation/FederationConfig.h"
#include "Federation/SiteNodeHelper.h"
#include <boost/test/unit_test.hpp>

import std;

namespace FederationUnitTests
{
    using namespace Common;
    using namespace Federation;
    using namespace Transport;

    template <typename Begin>
    static AsyncOperationSPtr WaitForCompletion(Begin begin)
    {
        auto done = std::make_shared<ManualResetEvent>(false);
        auto operation = begin([done](AsyncOperationSPtr const &) { done->Set(); });
        BOOST_REQUIRE(done->WaitOne(TimeSpan::FromSeconds(20)));
        return operation;
    }

    BOOST_AUTO_TEST_CASE(JoinLeaseAndRouteRequest)
    {
        auto const host = SiteNodeHelper::GetLoopbackAddress();
        auto const port = SiteNodeHelper::GetFederationPort();
        auto const seedId = NodeId::MinNodeId;
        SiteNodeHelper::DeleteTicketFile(seedId);
        KFinally([&] { SiteNodeHelper::DeleteTicketFile(seedId); });

        VoteConfig votes;
        votes.push_back(VoteEntryConfig(seedId, Federation::Constants::SeedNodeVoteType, SiteNodeHelper::BuildAddress(host, port)));
        FederationConfig::GetConfig().Votes = votes;

        auto seed = SiteNodeHelper::CreateSiteNode(seedId, host, port);
        auto peer = SiteNodeHelper::CreateSiteNode(NodeId(LargeInteger(0, 1)));
        auto const timeout = TimeSpan::FromSeconds(15);
        KFinally([&] { peer->Abort(); seed->Abort(); });
        for (auto const & node : {seed, peer})
        {
            auto open = WaitForCompletion([&](AsyncCallback const & callback) {
                return node->BeginOpen(timeout, callback);
            });
            BOOST_REQUIRE(node->EndOpen(open).IsSuccess());
            BOOST_REQUIRE(node->IsRouting);
        }

        StopwatchTime monitor, subject;
        BOOST_REQUIRE(peer->GetLeaseAgent().GetRemoteLeaseExpirationTime(seed->Instance.ToString(), monitor, subject));
        BOOST_REQUIRE(monitor > Stopwatch::Now());
        BOOST_REQUIRE(subject > Stopwatch::Now());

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
        BOOST_REQUIRE(seed->EndRouteRequest(route, reply).IsSuccess());
        BOOST_REQUIRE(reply && reply->Action == L"LoopbackReply");
        NodeInstance sender;
        BOOST_REQUIRE(reply->GetBody(sender));
        BOOST_REQUIRE(sender == seed->Instance);

        auto oneWay = WaitForCompletion([&](AsyncCallback const & callback) {
            return seed->BeginRoute(makeMessage(), peer->Id, peer->Instance.InstanceId,
                true, timeout, callback, seed->CreateAsyncOperationRoot());
        });
        BOOST_REQUIRE(seed->EndRoute(oneWay).IsSuccess());

        auto broadcast = WaitForCompletion([&](AsyncCallback const & callback) {
            return seed->BeginBroadcast(makeMessage(), false, callback, seed->CreateAsyncOperationRoot());
        });
        BOOST_REQUIRE(seed->EndBroadcast(broadcast).IsSuccess());

        std::vector<NodeInstance> targets{seed->Instance, peer->Instance};
        auto multicast = WaitForCompletion([&](AsyncCallback const & callback) {
            return seed->BeginMulticast(makeMessage(), targets, TimeSpan::FromSeconds(2),
                timeout, callback, seed->CreateAsyncOperationRoot());
        });
        std::vector<NodeInstance> failed, pending;
        BOOST_REQUIRE(seed->EndMulticast(multicast, failed, pending).IsSuccess());
        BOOST_REQUIRE(failed.empty() && pending.empty());

        {
            auto replies = seed->BroadcastRequest(makeMessage());
            BOOST_REQUIRE(replies);
            KFinally([&] { replies->Close(); });
            std::set<NodeInstance> senders;
            for (;;)
            {
                auto receive = WaitForCompletion([&](AsyncCallback const & callback) {
                    return replies->BeginReceive(timeout, callback, seed->CreateAsyncOperationRoot());
                });
                MessageUPtr response;
                BOOST_REQUIRE(replies->EndReceive(receive, response, sender).IsSuccess());
                if (!response) { break; }
                BOOST_REQUIRE(response->Action == L"LoopbackReply");
                senders.insert(sender);
            }
            BOOST_REQUIRE(senders == std::set<NodeInstance>(targets.begin(), targets.end()));
        }

        for (auto const & node : {peer, seed})
        {
            BOOST_REQUIRE(node->UnRegisterMessageHandler(Actor::GenericTestActor));
            auto close = WaitForCompletion([&](AsyncCallback const & callback) {
                return node->BeginClose(timeout, callback);
            });
            BOOST_REQUIRE(node->EndClose(close).IsSuccess());
        }
    }
}
