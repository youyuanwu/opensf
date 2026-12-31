// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Federation/ComponentImports.h"
#include "Federation/RoutingTableTypes.h"
#include "Federation/FederationMessage.h"
#include "Federation/FederationNeighborhoodRangeHeader.h"
#include "Federation/Neighborhood.h"
#include "Federation/SiteNodeHelper.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace FederationUnitTests
{
    using namespace Common;
    using namespace Transport;
    using namespace Federation;

    class RoutingTableTests
    {
    };

    const std::wstring prefix = L"addr_";
    int basePort_ = 10500;

    std::wstring AddressOfNode(std::size_t node)
    {
        CODING_ERROR_ASSERT(basePort_ + node < 65536);
        return wformatString("127.0.0.1:{0}", basePort_ + node);
    }

    SiteNodeSPtr CreateSiteNode(std::size_t low, bool initializeAsSeedNode = true)
    {
        std::wstring host = SiteNodeHelper::GetLoopbackAddress();
        std::wstring port = SiteNodeHelper::GetFederationPort();
        NodeId nodeId(LargeInteger(0, low));

        // override seednode config
        VoteConfig seedNodes;
        seedNodes.push_back(VoteEntryConfig(nodeId, Federation::Constants::SeedNodeVoteType, host + L":" + port));

        if (initializeAsSeedNode)
        {
            FederationConfig::GetConfig().Votes = seedNodes;
        }

        SiteNodeSPtr sitePtr = SiteNodeHelper::CreateSiteNode(nodeId, host, port);

        return sitePtr;
    }

    FederationPartnerNodeHeader CreateNodeHeader(std::size_t low, NodePhase::Enum phase, int nodeInstance, int tokenVersion)
    {
        NodeId id(LargeInteger(0, low));
        return FederationPartnerNodeHeader(NodeInstance(id, nodeInstance), phase, AddressOfNode(low), L"", 0, RoutingToken(NodeIdRange(), tokenVersion), Common::Uri(), false, L"", 1);
    }

    FederationPartnerNodeHeader CreateNodeHeader(std::size_t low, NodePhase::Enum phase)
    {
        return CreateNodeHeader(low, phase, 1, 0);
    }

    PartnerNodeSPtr CreatePtr(std::size_t low, NodePhase::Enum phase, SiteNodeSPtr const & siteNode)
    {
        return std::make_shared<PartnerNode>(CreateNodeHeader(low, phase), *(siteNode.get()));
    }

    void OpenSiteNode(SiteNodeSPtr & sitePtr)
    {
		sitePtr->Initialize(sitePtr);
		sitePtr->Table.Test_SetTestMode();
		sitePtr->Table.Bootstrap();
    }

    void CloseSiteNode(SiteNodeSPtr & sitePtr)
    {
		sitePtr->DeInitialize();
    }

    void FillTable(RoutingTable & table, std::size_t tableNodes[], int size)
    {
        for (int i = 0; i < size; i++)
        {
            std::size_t tableNode = tableNodes[i];

            table.Consider(CreateNodeHeader(tableNode, NodePhase::Inserting), true);
            table.Consider(CreateNodeHeader(tableNode, NodePhase::Routing));
        }
    }

    bool ContainsExactlyOne(std::vector<PartnerNodeSPtr> const& partnerNodes, NodeId nodeId)
    {
        std::size_t count = std::count_if(
            partnerNodes.begin(),
            partnerNodes.end(),
            [nodeId](PartnerNodeSPtr p) -> bool { return p->Id == nodeId; });

        return count == 1;
    }


    std::vector<RoutingToken> FindRoutingTokens(MessageHeaders & headers)
    {
        std::vector<RoutingToken> tokens;

		for (auto iter = headers.begin(); iter != headers.end(); ++iter)
		{
			if (iter->Id() == MessageHeaderId::FederationRoutingToken)
			{
				FederationRoutingTokenHeader header = iter->Deserialize<FederationRoutingTokenHeader>();
				tokens.push_back(header.Token);
			}
		}

        return tokens;
    }

    namespace RoutingTableTestsSuite
    {
    struct Cases : RoutingTableTests
    {
        void NodeRingTest();
        void NodeRingWithHoodSampleTest();
        void RoutingTableGetTest();
        void RoutingTableConsiderTest();
        void RoutingTableSetShutdownAndUnknownTest();
        void RoutingTableFindClosestTest();
        void RoutingTableGetRoutingHopTest();
        void RoutingTableGetHoodTest();
        void RoutingTableCompactTest();
        void RoutingTableGetPingTargetsTest();
        void RoutingTableSplitTokenTest();
        void RoutingTableProcessNeighborHeadersFailedTest();
    };

    void Cases::NodeRingTest()
    {
        FederationConfig::Test_Reset();

        SiteNodeSPtr sitePtr = CreateSiteNode(0);
        OpenSiteNode(sitePtr);

        NodeRing ring(CreatePtr(0, NodePhase::Routing, sitePtr));

        for (int i = 200; i > 0; i -= 10)
        {
            ring.AddNode(CreatePtr(i, NodePhase::Routing, sitePtr));
        }

        expect(ring.Size == 21) << fatal;

        for (std::size_t i = 0; i < 21; i++)
        {
            LargeInteger value(0, i * 10);
            NodeId id = ring.GetNode(i)->Instance.Id;
            expect(id == value) << fatal;
            expect(ring.FindSuccOrSamePosition(value) == i) << fatal;
            expect(ring.GetPred(i) == (i == 0? 20 : i - 1)) << fatal;
            expect(ring.GetSucc(i) == (i == 20? 0 : i + 1)) << fatal;
        }

        for (int i = 20; i > 0; i--)
        {
            LargeInteger value(0, i * 10);
            ring.RemoveNode(i);
            expect(ring.FindSuccOrSamePosition(value) == 0) << fatal;
        }

        CloseSiteNode(sitePtr);

        //SiteNodeHelper::DeleteTicketFile(sitePtr->Id);
        FederationConfig::Test_Reset();
    }

    void Cases::NodeRingWithHoodSampleTest()
    {
        FederationConfig::Test_Reset();

        SiteNodeSPtr sitePtr = CreateSiteNode(180);
        OpenSiteNode(sitePtr);

        NodeRingWithHood ring(sitePtr, 2);

        ring.AddNode(CreatePtr(10, NodePhase::Routing, sitePtr));
        ring.AddNode(CreatePtr(90, NodePhase::Routing, sitePtr));
        ring.AddNode(CreatePtr(150, NodePhase::Routing, sitePtr));
        ring.AddNode(CreatePtr(210, NodePhase::Routing, sitePtr));

        ring.ExtendPredHoodEdge();
        ring.ExtendPredHoodEdge();
        ring.ExtendSuccHoodEdge();
        ring.ExtendSuccHoodEdge();

        expect(ring.PredHoodEdge == 1 && ring.SuccHoodEdge == 0) << fatal;
        expect(ring.PredHoodCount == 2 && ring.SuccHoodCount == 2) << fatal;

        ring.AddNode(CreatePtr(9, NodePhase::Routing, sitePtr));
        expect(ring.PredHoodCount == 2 && ring.SuccHoodCount == 3) << fatal;
        ring.AddNode(CreatePtr(92, NodePhase::Routing, sitePtr));
        expect(ring.PredHoodCount == 3 && ring.SuccHoodCount == 3) << fatal;
        ring.AddNode(CreatePtr(50, NodePhase::Routing, sitePtr));
        expect(ring.PredHoodCount == 3 && ring.SuccHoodCount == 3) << fatal;

        ring.ExtendPredHoodEdge();
        ring.ExtendSuccHoodEdge();
        expect(ring.CompleteHoodRange) << fatal;
        expect(ring.PredHoodCount == 7 && ring.SuccHoodCount == 7) << fatal;

        ring.AddNode(CreatePtr(49, NodePhase::Routing, sitePtr));
        expect(ring.PredHoodCount == 8 && ring.SuccHoodCount == 8) << fatal;

        ring.BreakCompleteRing(2);
        expect(ring.PredHoodCount == 2 && ring.SuccHoodCount == 2) << fatal;

        // Release the sitePtr
        PartnerNodeSPtr const& ptr = ring.ThisNodePtr;
        PartnerNodeSPtr newPtr = std::make_shared<PartnerNode>(*ptr);
        ring.ReplaceNode(ring.ThisNode, newPtr);

        CloseSiteNode(sitePtr);

        FederationConfig::Test_Reset();
    }

    void Cases::RoutingTableGetTest()
    {
        FederationConfig::Test_Reset();

        SiteNodeSPtr sitePtr = CreateSiteNode(100);
        OpenSiteNode(sitePtr);

		RoutingTable table(sitePtr, FederationConfig::GetConfig().NeighborhoodSize);

        std::size_t tableNodes[] = {90, 110, 120};
        FillTable(table, tableNodes, 3);

        PartnerNodeSPtr partnerNode;

        // Verify Get
        NodeId correctNodeId(LargeInteger(0, 90));
        NodeInstance correctInstance(correctNodeId, 1);

        partnerNode = table.Get(correctInstance);
        expect(partnerNode) << fatal;
        expect(partnerNode->Id == correctNodeId) << fatal;

        partnerNode = table.Get(correctNodeId);
        expect(partnerNode) << fatal;
        expect(partnerNode->Id == correctNodeId) << fatal;

        // Get of incorrect Instance value should return null
        NodeInstance wrongInstance(correctNodeId, 2);
        partnerNode = table.Get(wrongInstance);
        expect(!partnerNode) << fatal;

        // Get of unknown entities should return null
        NodeId unknownNodeId(LargeInteger(0, 0));
        NodeInstance unknownInstance(unknownNodeId, 0);

        partnerNode = table.Get(unknownInstance);
        expect(!partnerNode) << fatal;

        partnerNode = table.Get(unknownNodeId);
        expect(!partnerNode) << fatal;

		table.CloseSiteNode();
        CloseSiteNode(sitePtr);

        FederationConfig::Test_Reset();
    }

    void Cases::RoutingTableConsiderTest()
    {
        FederationConfig::Test_Reset();

        SiteNodeSPtr sitePtr = CreateSiteNode(100);
        OpenSiteNode(sitePtr);

        RoutingTable & table = sitePtr->Table;

        PartnerNodeSPtr partnerNode;
        NodeId node90(LargeInteger(0, 90));
        NodeId node100(LargeInteger(0, 100));
        NodeId node110(LargeInteger(0, 110));

        // Consider on the SiteNode itself should be no-op
        table.Consider(CreateNodeHeader(100, NodePhase::Inserting), true);
        partnerNode = table.Get(node100);
        expect(partnerNode->Phase == NodePhase::Routing) << fatal;

        table.Consider(CreateNodeHeader(100, NodePhase::Inserting), false);
        partnerNode = table.Get(node100);
        expect(partnerNode->Phase == NodePhase::Routing) << fatal;

        table.Consider(CreateNodeHeader(100, NodePhase::Shutdown), true);
        partnerNode = table.Get(node100);
        expect(partnerNode->Phase == NodePhase::Routing) << fatal;

        table.Consider(CreateNodeHeader(100, NodePhase::Shutdown), false);
        partnerNode = table.Get(node100);
        expect(partnerNode->Phase == NodePhase::Routing) << fatal;

        std::size_t tableNodes[] = {90, 110, 120, 150};
        FillTable(table, tableNodes, 4);

        // Considers with previous/same/future Phase information
        table.Consider(CreateNodeHeader(90, NodePhase::Inserting), true);
        partnerNode = table.Get(node90);
        expect(partnerNode->Phase == NodePhase::Routing) << fatal;

        table.Consider(CreateNodeHeader(90, NodePhase::Inserting), false);
        partnerNode = table.Get(node90);
        expect(partnerNode->Phase == NodePhase::Routing) << fatal;

        table.Consider(CreateNodeHeader(90, NodePhase::Routing), true);
        partnerNode = table.Get(node90);
        expect(partnerNode->Phase == NodePhase::Routing) << fatal;

        table.Consider(CreateNodeHeader(90, NodePhase::Routing), false);
        partnerNode = table.Get(node90);
        expect(partnerNode->Phase == NodePhase::Routing) << fatal;

        table.Consider(CreateNodeHeader(90, NodePhase::Shutdown), true);
        partnerNode = table.Get(node90);
        expect(partnerNode->Phase == NodePhase::Shutdown) << fatal;

        table.Consider(CreateNodeHeader(110, NodePhase::Shutdown), false);
        partnerNode = table.Get(node110);
        expect(partnerNode->Phase == NodePhase::Shutdown) << fatal;

        // Considers with future token versions + later NodePhases
        NodeId node95(LargeInteger(0, 95));
        table.Consider(CreateNodeHeader(95, NodePhase::Inserting), true);

        FederationPartnerNodeHeader header = CreateNodeHeader(95, NodePhase::Inserting, 1, 100);
        table.Consider(header, false);
        partnerNode = table.Get(node95);
        expect(partnerNode->Phase == NodePhase::Inserting) << fatal;
        expect(partnerNode->Token.Version == 100) << fatal;

        header = CreateNodeHeader(95, NodePhase::Routing, 1, 200);
        table.Consider(header, false);
        partnerNode = table.Get(node95);
        expect(partnerNode->Phase == NodePhase::Routing) << fatal;
        expect(partnerNode->Token.Version == 200) << fatal;

        // Considers for Routing nodes etc. that are not yet in the Routing table
        NodeId node105(LargeInteger(0, 105));

        header = CreateNodeHeader(105, NodePhase::Routing);
        table.Consider(header, false);
        partnerNode = table.Get(node105);
        expect(partnerNode->Phase == NodePhase::Shutdown) << fatal;

        CloseSiteNode(sitePtr);

        FederationConfig::Test_Reset();
    }

    void Cases::RoutingTableSetShutdownAndUnknownTest()
    {
        FederationConfig::Test_Reset();

        SiteNodeSPtr sitePtr = CreateSiteNode(100);
        OpenSiteNode(sitePtr);

        RoutingTable & table = sitePtr->Table;

        std::size_t tableNodes[] = {90, 110, 120};
        FillTable(table, tableNodes, 3);

        PartnerNodeSPtr partnerNode;

        NodeId correctNodeId(LargeInteger(0, 90));
        NodeInstance correctInstance(correctNodeId, 1);
        NodeInstance wrongInstancePast(correctNodeId, 0);
        NodeInstance wrongInstanceFuture(correctNodeId, 2);

        partnerNode = table.Get(correctNodeId);
        expect(partnerNode->Phase == NodePhase::Routing) << fatal;

        // Try to shutdown with a 'past' instance (no-op)
        table.SetShutdown(wrongInstancePast, L"");
        partnerNode = table.Get(correctNodeId);
        expect(partnerNode->Phase == NodePhase::Routing) << fatal;

        // Try to shutdown with a 'future' instance (success)
        table.SetShutdown(wrongInstanceFuture, L"");
        partnerNode = table.Get(correctNodeId);
        expect(partnerNode->Phase == NodePhase::Shutdown) << fatal;

        // Try to shutdown the exact instance (success)
        correctNodeId = NodeId(LargeInteger(0, 110));
        correctInstance = NodeInstance(correctNodeId, 1);

        partnerNode = table.Get(correctNodeId);
        expect(partnerNode->Phase == NodePhase::Routing) << fatal;

        table.SetShutdown(correctInstance, L"");
        partnerNode = table.Get(correctNodeId);
        expect(partnerNode->Phase == NodePhase::Shutdown) << fatal;

        // Double shutdown (no-op)
        table.SetShutdown(correctInstance, L"");
        partnerNode = table.Get(correctNodeId);
        expect(partnerNode->Phase == NodePhase::Shutdown) << fatal;

        // Try to make a partner unknown (success)
        expect(!partnerNode->IsUnknown) << fatal;
        table.SetUnknown(correctInstance, L"");
        expect(partnerNode->IsUnknown) << fatal;

        // Try to make a previous or future instance unknown (no-op)
        correctNodeId = NodeId(LargeInteger(0, 120));
        correctInstance = NodeInstance(correctNodeId, 1);
        wrongInstancePast = NodeInstance(correctNodeId, 0);
        wrongInstanceFuture = NodeInstance(correctNodeId, 2);

        partnerNode = table.Get(correctInstance);
        expect(partnerNode->Phase == NodePhase::Routing) << fatal;

        expect(!partnerNode->IsUnknown) << fatal;
        table.SetUnknown(wrongInstancePast, L"");
        expect(!partnerNode->IsUnknown) << fatal;

        table.SetUnknown(wrongInstanceFuture, L"");
        expect(!partnerNode->IsUnknown) << fatal;

        table.SetUnknown(correctInstance, L"");
        expect(partnerNode->IsUnknown) << fatal;

        CloseSiteNode(sitePtr);

        FederationConfig::Test_Reset();
    }

    void Cases::RoutingTableFindClosestTest()
    {
        FederationConfig::Test_Reset();

        SiteNodeSPtr sitePtr = CreateSiteNode(100);
        OpenSiteNode(sitePtr);

        RoutingTable & table = sitePtr->Table;

        std::size_t tableNodes[] = {60, 70, 80, 90, 110, 120, 130, 140, 150, 160};
        FillTable(table, tableNodes, 10);

        PartnerNodeSPtr node;
        NodeId node130(LargeInteger(0, 130));
        NodeId node140(LargeInteger(0, 140));
        NodeId node150(LargeInteger(0, 150));
        NodeId node160(LargeInteger(0, 160));

        // Test all interesting points for Node 140
        // Range is defined as (low midpoint, high midpoint]
        node = table.FindClosest(NodeId(LargeInteger(0, 140)), L"");
        expect(node->Instance.Id == node140) << fatal;

        node = table.FindClosest(NodeId(LargeInteger(0, 139)), L"");
        expect(node->Instance.Id == node140) << fatal;

        node = table.FindClosest(NodeId(LargeInteger(0, 141)), L"");
        expect(node->Instance.Id == node140) << fatal;

        node = table.FindClosest(NodeId(LargeInteger(0, 136)), L"");
        expect(node->Instance.Id == node140) << fatal;

        node = table.FindClosest(NodeId(LargeInteger(0, 145)), L"");
        expect(node->Instance.Id == node140) << fatal;

        node = table.FindClosest(NodeId(LargeInteger(0, 135)), L"");
        expect(node->Instance.Id == node130) << fatal;

        node = table.FindClosest(NodeId(LargeInteger(0, 146)), L"");
        expect(node->Instance.Id == node150) << fatal;

        // Unknown\Shutdown nodes should not be found...
        table.SetShutdown(NodeInstance(node150, 1), L"");
        node = table.FindClosest(NodeId(LargeInteger(0, 152)), L"");
        expect(node->Instance.Id == node160) << fatal;

        table.SetUnknown(NodeInstance(node160, 1), L"");
        node = table.FindClosest(NodeId(LargeInteger(0, 152)), L"");
        expect(node->Instance.Id == node140) << fatal;

        // Unknown nodes SHOULD be found if there are no other Routing nodes available
        table.SetShutdown(NodeInstance(NodeId(LargeInteger(0, 110)), 1), L"");
        table.SetShutdown(NodeInstance(NodeId(LargeInteger(0, 120)), 1), L"");
        table.SetShutdown(NodeInstance(NodeId(LargeInteger(0, 130)), 1), L"");
        table.SetShutdown(NodeInstance(NodeId(LargeInteger(0, 140)), 1), L"");

        node = table.FindClosest(NodeId(LargeInteger(0, 152)), L"");
        expect(node->Instance.Id == node160) << fatal;

        // Null should be returned if FindClosest fails
        SiteNodeSPtr sitePtrEmpty = CreateSiteNode(0);
        RoutingTable emptyTable(sitePtrEmpty, 2);

        node = emptyTable.FindClosest(NodeId(LargeInteger(0, 0)), L"");
        expect(!node) << fatal;

        OpenSiteNode(sitePtrEmpty);
        emptyTable.CloseSiteNode();
        CloseSiteNode(sitePtrEmpty);

        CloseSiteNode(sitePtr);

        FederationConfig::Test_Reset();
    }

    void Cases::RoutingTableGetRoutingHopTest()
    {
        FederationConfig::Test_Reset();

        SiteNodeSPtr sitePtr = CreateSiteNode(100);
        OpenSiteNode(sitePtr);

        RoutingTable & table = sitePtr->Table;

        std::size_t tableNodes[] = {90, 110, 120, 130, 140, 150};
        FillTable(table, tableNodes, 6);

        PartnerNodeSPtr node;
        bool ownsToken = false;
        NodeId node100(LargeInteger(0, 100));
        NodeId node130(LargeInteger(0, 130));
        NodeId node140(LargeInteger(0, 140));
        NodeId node150(LargeInteger(0, 150));

		sitePtr->Test_SetToken(RoutingToken(NodeIdRange(LargeInteger(0, 96), LargeInteger(0, 105)), 1));

        // Check a routing hop arriving at the current node
        node = table.GetRoutingHop(NodeId(LargeInteger(0, 100)), L"", 0, ownsToken);
        expect(node->Instance.Id == node100) << fatal;
        expect(ownsToken) << fatal;

        node = table.GetRoutingHop(NodeId(LargeInteger(0, 102)), L"", 0, ownsToken);
        expect(node->Instance.Id == node100) << fatal;
        expect(ownsToken) << fatal;

        // Check a routing hop arriving at some other node
        node = table.GetRoutingHop(NodeId(LargeInteger(0, 142)), L"", 0, ownsToken);
        expect(node->Instance.Id == node140) << fatal;
        expect(!ownsToken) << fatal;

        // Unknown nodes should again not be found for a hop...
        table.SetUnknown(NodeInstance(node140, 1), L"");
        node = table.GetRoutingHop(NodeId(LargeInteger(0, 142)), L"", 0, ownsToken);
        expect(node->Instance.Id == node150) << fatal;
        expect(!ownsToken) << fatal;

        table.SetShutdown(NodeInstance(node150, 1), L"");
        node = table.GetRoutingHop(NodeId(LargeInteger(0, 142)), L"", 0, ownsToken);
        expect(node->Instance.Id == node130) << fatal;
        expect(!ownsToken) << fatal;

        CloseSiteNode(sitePtr);

        FederationConfig::Test_Reset();
    }

    void Cases::RoutingTableGetHoodTest()
    {
        FederationConfig::Test_Reset();

        FederationConfig::GetConfig().NeighborhoodSize = 2;

        SiteNodeSPtr sitePtr = CreateSiteNode(100);
        OpenSiteNode(sitePtr);

        RoutingTable & table = sitePtr->Table;

        PartnerNodeSPtr node;
        NodeIdRange nodeIdRange;
        NodeId node90(LargeInteger(0, 90));
        NodeId node110(LargeInteger(0, 110));
        NodeId node120(LargeInteger(0, 120));
        NodeId node140(LargeInteger(0, 140));
        NodeId node150(LargeInteger(0, 150));
        std::vector<PartnerNodeSPtr> hoodNodes;
        std::vector<PartnerNodeSPtr> extHoodNodes;

        // Try an empty table (0 table nodes)
        table.GetExtendedHood(extHoodNodes);
        nodeIdRange = table.GetHood(hoodNodes);

        expect(nodeIdRange.IsFull) << fatal;
        expect(hoodNodes.size() == 0) << fatal;
        expect(extHoodNodes.size() == 0) << fatal;
        expect(IsMissingFromNeighborhood(table, NodeInstance(node90, 1)));
        expect(!IsMissingFromNeighborhood(table, sitePtr->Instance));

        // Test wrap around + size == 1 (1 table node)
        std::size_t tableNodes[] = {90};
        FillTable(table, tableNodes, 1);

        hoodNodes.clear();
        extHoodNodes.clear();
        table.GetExtendedHood(extHoodNodes);
        nodeIdRange = table.GetHood(hoodNodes);

        expect(nodeIdRange.IsFull) << fatal;
        expect(hoodNodes.size() == 1) << fatal;
        expect(ContainsExactlyOne(hoodNodes, node90)) << fatal;

        expect(extHoodNodes.size() == 1) << fatal;
        expect(ContainsExactlyOne(extHoodNodes, node90)) << fatal;

        // Test wrap around + size < full neighborhood (3 table nodes)
        std::size_t tableNodes1[] = {110, 120};
        FillTable(table, tableNodes1, 2);

        hoodNodes.clear();
        extHoodNodes.clear();
        table.GetExtendedHood(extHoodNodes);
        nodeIdRange = table.GetHood(hoodNodes);

        expect(nodeIdRange.IsFull) << fatal;
        expect(hoodNodes.size() == 3) << fatal;
        expect(ContainsExactlyOne(hoodNodes, node90)) << fatal;
        expect(ContainsExactlyOne(hoodNodes, node110)) << fatal;
        expect(ContainsExactlyOne(hoodNodes, node120)) << fatal;

        expect(extHoodNodes.size() == 3) << fatal;
        expect(ContainsExactlyOne(extHoodNodes, node90)) << fatal;
        expect(ContainsExactlyOne(extHoodNodes, node110)) << fatal;
        expect(ContainsExactlyOne(extHoodNodes, node120)) << fatal;

        // Test wrap around + size > full neighborhood (6 table nodes)
        std::size_t tableNodes2[] = {130, 140, 150 };
        FillTable(table, tableNodes2, 3);

        hoodNodes.clear();
        extHoodNodes.clear();
        table.GetExtendedHood(extHoodNodes);
        nodeIdRange = table.GetHood(hoodNodes);

        expect(nodeIdRange.Begin == node150) << fatal;
        expect(nodeIdRange.End == node120) << fatal;
        expect(!IsMissingFromNeighborhood(table, NodeInstance(node90, 1)));
        expect(IsMissingFromNeighborhood(table, NodeInstance(node90, 0)));
        expect(!IsMissingFromNeighborhood(table, NodeInstance(node140, 0)));
        expect(hoodNodes.size() == 4) << fatal;
        expect(ContainsExactlyOne(hoodNodes, node90)) << fatal;
        expect(ContainsExactlyOne(hoodNodes, node110)) << fatal;
        expect(ContainsExactlyOne(hoodNodes, node120)) << fatal;
        expect(ContainsExactlyOne(hoodNodes, node150)) << fatal;

        expect(extHoodNodes.size() == 4) << fatal;
        expect(ContainsExactlyOne(extHoodNodes, node90)) << fatal;
        expect(ContainsExactlyOne(extHoodNodes, node110)) << fatal;
        expect(ContainsExactlyOne(extHoodNodes, node120)) << fatal;
        expect(ContainsExactlyOne(extHoodNodes, node150)) << fatal;

        // All nodes should be included for GetHood
        // Only unknown nodes should be included for GetExtendedHood
        table.SetShutdown(NodeInstance(node90, 1), L"");
        table.SetUnknown(NodeInstance(node150, 1), L"");
        expect(IsMissingFromNeighborhood(table, NodeInstance(node90, 1)));

        hoodNodes.clear();
        extHoodNodes.clear();
        table.GetExtendedHood(extHoodNodes);
        nodeIdRange = table.GetHood(hoodNodes);

        expect(nodeIdRange.Begin == node150) << fatal;
        expect(nodeIdRange.End == node120) << fatal;
        expect(hoodNodes.size() == 4) << fatal;
        expect(ContainsExactlyOne(hoodNodes, node90)) << fatal;
        expect(ContainsExactlyOne(hoodNodes, node110)) << fatal;
        expect(ContainsExactlyOne(hoodNodes, node120)) << fatal;
        expect(ContainsExactlyOne(hoodNodes, node150)) << fatal;

        expect(extHoodNodes.size() == 4) << fatal;
        expect(ContainsExactlyOne(extHoodNodes, node110)) << fatal;
        expect(ContainsExactlyOne(extHoodNodes, node120)) << fatal;
        expect(ContainsExactlyOne(extHoodNodes, node140)) << fatal;
        expect(ContainsExactlyOne(extHoodNodes, node150)) << fatal;

        CloseSiteNode(sitePtr);

        FederationConfig::Test_Reset();
    }

    void Cases::RoutingTableCompactTest()
    {
        FederationConfig::Test_Reset();

        FederationConfig::GetConfig().NeighborhoodSize = 2;

        SiteNodeSPtr sitePtr = CreateSiteNode(100);
        OpenSiteNode(sitePtr);

        RoutingTable & table = sitePtr->Table;

        NodeIdRange nodeIdRange;
        NodeId node80(LargeInteger(0, 80));
        NodeId node120(LargeInteger(0, 120));
        std::vector<PartnerNodeSPtr> hoodNodes;

        std::size_t tableNodes[] = {70, 80, 90, 110, 120, 130};
        FillTable(table, tableNodes, 6);
        table.SetShutdown(NodeInstance(node120, 1), L"");

        expect(table.Size == 7) << fatal;
        nodeIdRange = table.GetHood(hoodNodes);
        expect(nodeIdRange.Begin == node80 && nodeIdRange.End == node120) << fatal;

        table.TestCompact();
        expect(table.Size == 5) << fatal;
        nodeIdRange = table.GetHood(hoodNodes);
        expect(nodeIdRange.Begin == node80 && nodeIdRange.End == node120) << fatal;

        CloseSiteNode(sitePtr);

        FederationConfig::Test_Reset();
    }

    void Cases::RoutingTableGetPingTargetsTest()
    {
        FederationConfig::Test_Reset();

        SiteNodeSPtr sitePtr = CreateSiteNode(100);
        OpenSiteNode(sitePtr );

        RoutingTable & table = sitePtr->Table;

        PartnerNodeSPtr node;
        NodeIdRange nodeIdRange;
        NodeId node90(LargeInteger(0, 90));
        NodeId node110(LargeInteger(0, 110));
        NodeId node120(LargeInteger(0, 120));
        NodeId node150(LargeInteger(0, 150));
        std::vector<PartnerNodeSPtr> pingTargets;

        // Try an empty table (0 table nodes)
        table.GetPingTargets(pingTargets);

        expect(pingTargets.size() == 0) << fatal;

        // 1 ping target
        std::size_t tableNodes[] = {90};
        FillTable(table, tableNodes, 1);

        pingTargets.clear();
        table.GetPingTargets(pingTargets);

        expect(pingTargets.size() == 1) << fatal;
        expect(ContainsExactlyOne(pingTargets, node90)) << fatal;

        // Returns the immediate pred+succ but not the edge node 120?
        std::size_t tableNodes1[] = {110, 120};
        FillTable(table, tableNodes1, 2);

        pingTargets.clear();
        table.GetPingTargets(pingTargets);

        expect(pingTargets.size() == 2) << fatal;
        expect(ContainsExactlyOne(pingTargets, node90)) << fatal;
        expect(ContainsExactlyOne(pingTargets, node110)) << fatal;

        // Return the immediate pred+succ and both edges
        std::size_t tableNodes2[] = {130, 140, 150};
        FillTable(table, tableNodes2, 3);

        pingTargets.clear();
        table.GetPingTargets(pingTargets);

        expect(pingTargets.size() == 4) << fatal;
        expect(ContainsExactlyOne(pingTargets, node90)) << fatal;
        expect(ContainsExactlyOne(pingTargets, node110)) << fatal;
        expect(ContainsExactlyOne(pingTargets, node120)) << fatal;
        expect(ContainsExactlyOne(pingTargets, node150)) << fatal;

        // Shutdown nodes should not be included for GetPingTargets
        table.SetShutdown(NodeInstance(node90, 1), L"");
        table.SetUnknown(NodeInstance(node150, 1), L"");

        pingTargets.clear();
        table.GetPingTargets(pingTargets);

        expect(pingTargets.size() == 3) << fatal;
        expect(ContainsExactlyOne(pingTargets, node110)) << fatal;
        expect(ContainsExactlyOne(pingTargets, node120)) << fatal;
        expect(ContainsExactlyOne(pingTargets, node150)) << fatal;

        CloseSiteNode(sitePtr);

        // Verify that only the pred+succ and edges are returned by using a larger neighborhood
        FederationConfig::GetConfig().NeighborhoodSize = 4;

        sitePtr = CreateSiteNode(300);
        OpenSiteNode(sitePtr);

        RoutingTable & newTable = sitePtr->Table;

        std::size_t tableNodes3[] = {290, 280, 270, 260, 250, 310, 320, 330, 340, 350};
        FillTable(newTable, tableNodes3, 10);

        NodeId node260(LargeInteger(0, 260));
        NodeId node290(LargeInteger(0, 290));
        NodeId node310(LargeInteger(0, 310));
        NodeId node340(LargeInteger(0, 340));

        pingTargets.clear();
        newTable.GetPingTargets(pingTargets);

        expect(pingTargets.size() == 4) << fatal;
        expect(ContainsExactlyOne(pingTargets, node260)) << fatal;
        expect(ContainsExactlyOne(pingTargets, node290)) << fatal;
        expect(ContainsExactlyOne(pingTargets, node310)) << fatal;
        expect(ContainsExactlyOne(pingTargets, node340)) << fatal;

        CloseSiteNode(sitePtr);

        FederationConfig::Test_Reset();
    }

    void Cases::RoutingTableSplitTokenTest()
    {
        FederationConfig::Test_Reset();

        SiteNodeSPtr sitePtr = CreateSiteNode(256);
        OpenSiteNode(sitePtr);

        RoutingTable & table = sitePtr->Table;

        PartnerNodeSPtr partnerNodePred = CreatePtr(128, NodePhase::Routing, sitePtr);
        PartnerNodeSPtr partnerNodeSucc = CreatePtr(384, NodePhase::Routing, sitePtr);
        std::vector<FederationRoutingTokenHeader> tokens;

        // Token should start as Full and with a version of 1
        expect(sitePtr->Token.Version == 1) << fatal;
        expect(sitePtr->Token.IsFull) << fatal;

        table.TrySplitToken(partnerNodePred, tokens);
        table.TrySplitToken(partnerNodeSucc, tokens);

        // Range is defined as (low midpoint, high midpoint]
        expect(tokens.size() == 2) << fatal;
        expect(sitePtr->Token.Version == 3) << fatal;
        expect(sitePtr->Token.Range.Begin == NodeId(LargeInteger(0, 193))) << fatal;
        expect(sitePtr->Token.Range.End == NodeId(LargeInteger(0, 320))) << fatal;

        CloseSiteNode(sitePtr);

        FederationConfig::Test_Reset();
    }

    void Cases::RoutingTableProcessNeighborHeadersFailedTest()
    {
        FederationConfig::Test_Reset();

        SiteNodeSPtr sitePtr = CreateSiteNode(100);

        OpenSiteNode(sitePtr);
        RoutingTable & table = sitePtr->Table;

        auto checkException = [](RoutingTable & routingTable, MessageUPtr & message)
        {
            bool exceptionThrown = false;
            Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;

            try
            {
                NodeInstance from(NodeId::MinNodeId, 0);
                routingTable.ProcessNeighborHeaders(*message, from, L"", true);
            }
            catch (std::system_error error)
            {
                exceptionThrown = true;
            }

            expect(exceptionThrown) << fatal;
        };

        // More than 1 NeighborhoodRange header is invalid
        FederationNeighborhoodRangeHeader neighborhoodRangeHeader;
        auto badMessageTooManyRanges = FederationMessage::GetTokenTransfer().CreateMessage();
        badMessageTooManyRanges->Headers.Add<FederationNeighborhoodRangeHeader>(neighborhoodRangeHeader);
        badMessageTooManyRanges->Headers.Add<FederationNeighborhoodRangeHeader>(neighborhoodRangeHeader);
        checkException(table, badMessageTooManyRanges);

        // More than 2 RoutingToken headers is invalid
        FederationRoutingTokenHeader tokenHeader;
        auto badMessageTooManyTokens = FederationMessage::GetTokenTransfer().CreateMessage();
        badMessageTooManyTokens->Headers.Add<FederationRoutingTokenHeader>(tokenHeader);
        badMessageTooManyTokens->Headers.Add<FederationRoutingTokenHeader>(tokenHeader);
        badMessageTooManyTokens->Headers.Add<FederationRoutingTokenHeader>(tokenHeader);
        checkException(table, badMessageTooManyTokens);

        CloseSiteNode(sitePtr);
        FederationConfig::Test_Reset();
    }

    static const boost::ut::suite<"RoutingTableTestsSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "RoutingTableTestsSuite/NodeRingTest"_test = [] { Cases().NodeRingTest(); };
        "RoutingTableTestsSuite/NodeRingWithHoodSampleTest"_test = [] { Cases().NodeRingWithHoodSampleTest(); };
        "RoutingTableTestsSuite/RoutingTableGetTest"_test = [] { Cases().RoutingTableGetTest(); };
        "RoutingTableTestsSuite/RoutingTableConsiderTest"_test = [] { Cases().RoutingTableConsiderTest(); };
        "RoutingTableTestsSuite/RoutingTableSetShutdownAndUnknownTest"_test = [] { Cases().RoutingTableSetShutdownAndUnknownTest(); };
        "RoutingTableTestsSuite/RoutingTableFindClosestTest"_test = [] { Cases().RoutingTableFindClosestTest(); };
        "RoutingTableTestsSuite/RoutingTableGetRoutingHopTest"_test = [] { Cases().RoutingTableGetRoutingHopTest(); };
        "RoutingTableTestsSuite/RoutingTableGetHoodTest"_test = [] { Cases().RoutingTableGetHoodTest(); };
        "RoutingTableTestsSuite/RoutingTableCompactTest"_test = [] { Cases().RoutingTableCompactTest(); };
        "RoutingTableTestsSuite/RoutingTableGetPingTargetsTest"_test = [] { Cases().RoutingTableGetPingTargetsTest(); };
        "RoutingTableTestsSuite/RoutingTableSplitTokenTest"_test = [] { Cases().RoutingTableSplitTokenTest(); };
        "RoutingTableTestsSuite/RoutingTableProcessNeighborHeadersFailedTest"_test = [] { Cases().RoutingTableProcessNeighborHeadersFailedTest(); };
    };
    }
}
