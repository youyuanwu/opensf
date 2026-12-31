// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Federation/ComponentImports.h"
#include "Federation/NodeTypes.h"
#include "Transport/MessageHeader.h"
#include "Federation/FederationPartnerNodeHeader.h"

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace FederationUnitTests
{
    using namespace std;
    using namespace Common;
    using namespace Federation;

    class RoutingTokenTests
    {
    };

    namespace RoutingTokenTestsSuite
    {
    struct Cases : RoutingTokenTests
    {
        void TestEmptyTokenConstructor();
        void TestVersionIsCorrect();
        void TestRangeArithmeticIsCorrect();
        void TestAccept();
        void AcceptThrow();
    };

    void Cases::TestEmptyTokenConstructor()
    {
        RoutingToken token = RoutingToken();
        expect(token.IsEmpty) << fatal;
        expect(!token.IsFull) << fatal;
        expect(token.Version == 0) << fatal;

        RoutingToken token2 = token;
        expect(token2.IsEmpty) << fatal;
        expect(!token2.IsFull) << fatal;
        expect(token2.Version == 0) << fatal;

    }

    void Cases::TestVersionIsCorrect()
    {
        RoutingToken token(NodeIdRange::Empty, 1);
        expect(token.Version == 1) << fatal;
        expect(!token.IsRecoverySafe(0)) << fatal;
        expect(token.IsRecoverySafe(1)) << fatal;

        RoutingToken token1(NodeIdRange::Empty, 3ULL << sizeof(unsigned int) * 8);
        expect(!token1.IsMergeSafe(1ULL << sizeof(unsigned int) * 8)) << fatal;
        expect(token1.IsMergeSafe((3ULL << sizeof(unsigned int) * 8) - 1)) << fatal;
        token1.IncrementRecoveryVersion();
        expect(token1.Version == 4ULL << sizeof(unsigned int) * 8) << fatal;
    }

    void Cases::TestRangeArithmeticIsCorrect()
    {
        NodeId middle(LargeInteger(4, 0));
        RoutingToken token(NodeIdRange(NodeId(LargeInteger(3, 3)), NodeId::MaxNodeId), 1);
        expect(token.Contains(middle)) << fatal;
        RoutingToken token1(NodeIdRange(NodeId::MinNodeId, NodeId(LargeInteger(3, 2))), 1);
        expect(token.IsPredAdjacent(token1)) << fatal;
        expect(token1.IsSuccAdjacent(token)) << fatal;
    }

    void Cases::TestAccept()
    {
        NodeId start1(LargeInteger(0, 7));
        NodeId end1(LargeInteger(1, 1));
        NodeId start2(LargeInteger(9,1));
        NodeId end2(LargeInteger(0,6));
        NodeId start3(LargeInteger(1,2));
        NodeId end3(LargeInteger(3,3));
        RoutingToken token1(NodeIdRange(start1, end1), 1);
        RoutingToken token2(NodeIdRange(start2, end2), 1);
        RoutingToken token3(NodeIdRange(start3, end3), 1);
        RoutingToken token4(NodeIdRange(start1, end1), 0);
        RoutingToken token5(NodeIdRange(start1, start1), 1);

        expect(token1.Accept(token2, NodeId(LargeInteger(9,2)))) << fatal;
        expect(token1.Range.Begin == start2) << fatal;
        expect(token1.Range.End == end1) << fatal;
        expect(token1.Accept(token3, NodeId(LargeInteger(1,3)))) << fatal;
        expect(token1.Range.Begin == start2) << fatal;
        expect(token1.Range.End == end3) << fatal;
        expect(!token2.Accept(token3, NodeId(LargeInteger(2,4)))) << fatal;
        expect(!token5.Accept(token3, NodeId(LargeInteger(9,2)))) << fatal;
    }

    void Cases::AcceptThrow()
    {
        NodeId start1(LargeInteger(0, 7));
        NodeId end1(LargeInteger(1, 1));
        RoutingToken token1(NodeIdRange(start1, end1), 1);
        RoutingToken token2(NodeIdRange(start1, end1), 0);

        Assert::DisableDebugBreakInThisScope disableDebugBreakInThisScope;
        expect(boost::ut::throws<std::system_error>([&] { token2.Accept(token1, NodeId(LargeInteger(0, 8))); })) << fatal; // microsoft::windows_error::assertion_failure
    }

    static const boost::ut::suite<"RoutingTokenTestsSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "RoutingTokenTestsSuite/TestEmptyTokenConstructor"_test = [] { Cases().TestEmptyTokenConstructor(); };
        "RoutingTokenTestsSuite/TestVersionIsCorrect"_test = [] { Cases().TestVersionIsCorrect(); };
        "RoutingTokenTestsSuite/TestRangeArithmeticIsCorrect"_test = [] { Cases().TestRangeArithmeticIsCorrect(); };
        "RoutingTokenTestsSuite/TestAccept"_test = [] { Cases().TestAccept(); };
        "RoutingTokenTestsSuite/AcceptThrow"_test = [] { Cases().AcceptThrow(); };
    };
    }

//#pragma region Helper Methods
//        const wstring prefix = L"addr_";
//
//        NodeConfig CreateNodeConfig(size_t low)
//        {
//            NodeId id(LargeInteger(0, low));
//            return NodeConfig(prefix + id.ToString(), id);
//        }
//
//        FederationPartnerNodeHeader CreateNodeHeader(size_t low, NodePhase::Enum phase)
//        {
//            NodeId id(LargeInteger(0, low));
//            return FederationPartnerNodeHeader(NodeInstance(id, 0), phase, prefix + id.ToString());
//        }
//
//        PartnerNodeSPtr CreatePtr(size_t low, NodePhase::Enum phase, SiteNodeSPtr siteNode)
//        {
//            return make_shared<PartnerNode>(CreateNodeHeader(low, phase), siteNode);
//        }
//
//        NodeIdRange CreateRange(uint64 low1, uint64 high1, uint64 low2, uint64 high2, bool isFull)
//        {
//            NodeId id1(LargeInteger(low1, high1));
//            NodeId id2(LargeInteger(low2, high2));
//            return NodeIdRange(id1, id2, isFull);
//        }
//#pragma endregion Helper Methods
}
