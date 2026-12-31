// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Federation/ComponentImports.h"
#include "Federation/NodeIdRange.h"

import std;
import boost.ut;
import opensf.federation.ranges;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace FederationUnitTests
{
    using namespace Common;
    using namespace Federation;

    class NodeIdRangeTableTests
    {
    };

    namespace NodeIdRangeTableTestsSuite
    {
    struct Cases : NodeIdRangeTableTests
    {
        void SimpleTestFull();
        void SimpleTestWrap();
        void SimpleTestAddPartialThenFull();
        void BasicTest();
        void DuplicateTest();
        void WrappingRangeTest();
        void FromFederationTest();
        void OverlappedRangeTest();
        void RandomTest();
    };

    void Cases::SimpleTestFull()
    {
        NodeIdRangeTable table;
        expect(!(table.AreAllRangesReceived)) << fatal;
        table.AddRange(NodeIdRange::Full);
        expect(table.AreAllRangesReceived) << fatal;
    }

    void Cases::SimpleTestWrap()
    {
        NodeIdRangeTable table;
        expect(!(table.AreAllRangesReceived)) << fatal;

        NodeId end(LargeInteger::RandomLargeInteger_());
        NodeId start(end.IdValue + LargeInteger::One);

        table.AddRange(NodeIdRange(start, end));
        expect(table.AreAllRangesReceived) << fatal;
    }

    void Cases::SimpleTestAddPartialThenFull()
    {
        NodeIdRangeTable table;
        expect(!(table.AreAllRangesReceived)) << fatal;

        NodeId start(LargeInteger::RandomLargeInteger_());
        NodeId end(start.IdValue + LargeInteger(0, 100));

        table.AddRange(NodeIdRange(start, end));

        expect(!(table.AreAllRangesReceived)) << fatal;

        table.AddRange(NodeIdRange::Full);

        expect(table.AreAllRangesReceived) << fatal;
    }

    void Cases::BasicTest()
    {
        NodeIdRangeTable table;

        expect(!(table.AreAllRangesReceived)) << fatal;

        NodeIdRange first(NodeId::MinNodeId, NodeId(LargeInteger(0, 150)));
        NodeIdRange second(first.End.IdValue + LargeInteger::One, NodeId(LargeInteger(150, 150)));
        NodeIdRange third(second.End + LargeInteger::One, NodeId::MaxNodeId);

        table.AddRange(second);

        expect(!(table.AreAllRangesReceived)) << fatal;

        auto snapshot = table;
        expect(std::distance(snapshot.begin(), snapshot.end()) == 2) << fatal;
        expect(*snapshot.begin() == first) << fatal;
        expect(*std::next(snapshot.begin()) == third) << fatal;

        table.AddRange(first);

        expect(!(table.AreAllRangesReceived)) << fatal;

        for (auto range : table)
        {
            expect(range == third) << fatal;
        }

        table.AddRange(third);

        expect(table.AreAllRangesReceived) << fatal;
        expect(table.begin() == table.end()) << fatal;
        expect(2 == std::distance(snapshot.begin(), snapshot.end())) << fatal;
    }

    void Cases::DuplicateTest()
    {
        NodeIdRangeTable table;

        expect(!(table.AreAllRangesReceived)) << fatal;

        NodeIdRange first(NodeId::MinNodeId, NodeId(LargeInteger(0, 150)));
        NodeIdRange second(first.End.IdValue + LargeInteger::One, NodeId(LargeInteger(150, 150)));
        NodeIdRange third(second.End + LargeInteger::One, NodeId::MaxNodeId);

        table.AddRange(second);
        table.AddRange(second); // Add twice

        expect(!(table.AreAllRangesReceived)) << fatal;

        for (auto range : table)
        {
            expect(range == first || range == third) << fatal;
        }

        table.AddRange(first);

        NodeIdRange overlapDuplicate(NodeId(LargeInteger(0, 80)), NodeId(LargeInteger(80, 80)));

        table.AddRange(overlapDuplicate);

        expect(!(table.AreAllRangesReceived)) << fatal;

        for (auto range : table)
        {
            expect(range == third) << fatal;
        }

        table.AddRange(third);

        expect(table.AreAllRangesReceived) << fatal;

        NodeIdRange overlapDuplicate2(NodeId(LargeInteger(80, 80)), NodeId(LargeInteger(0, 80)));

        table.AddRange(overlapDuplicate2);

        expect(table.AreAllRangesReceived) << fatal;
    }

    void Cases::WrappingRangeTest()
    {
        NodeIdRangeTable table;

        expect(!(table.AreAllRangesReceived)) << fatal;

        NodeIdRange first(NodeId(LargeInteger(150, 150)), NodeId(LargeInteger(0, 150)));
        NodeIdRange second(first.End.IdValue + LargeInteger::One, first.Begin.IdValue - LargeInteger::One);

        table.AddRange(first);

        expect(!(table.AreAllRangesReceived)) << fatal;

        for (auto range : table)
        {
            expect(range == second) << fatal;
        }

        table.AddRange(second);

        expect(table.AreAllRangesReceived) << fatal;
    }

    // An FederationTest was failing because of a bug in the RangeTable, this CIT used traces
    // to recreate the scenario to find and fix the bug.
    void Cases::FromFederationTest()
    {
        NodeIdRangeTable table;

        std::vector<std::pair<std::wstring, std::wstring>> nodeIdRanges;
        nodeIdRanges.push_back(std::make_pair(L"80000000000000000000000000002801", L"8"));
        nodeIdRanges.push_back(std::make_pair(L"9", L"18"));
        nodeIdRanges.push_back(std::make_pair(L"39", L"48"));
        nodeIdRanges.push_back(std::make_pair(L"49", L"58"));
        nodeIdRanges.push_back(std::make_pair(L"19", L"28"));
        nodeIdRanges.push_back(std::make_pair(L"29", L"38"));
        nodeIdRanges.push_back(std::make_pair(L"881", L"3000"));
        nodeIdRanges.push_back(std::make_pair(L"89", L"c8"));
        nodeIdRanges.push_back(std::make_pair(L"79", L"88"));
        nodeIdRanges.push_back(std::make_pair(L"69", L"78"));
        nodeIdRanges.push_back(std::make_pair(L"59", L"68"));
        nodeIdRanges.push_back(std::make_pair(L"c9", L"880"));
        nodeIdRanges.push_back(std::make_pair(L"3001", L"80000000000000000000000000002800"));

        std::size_t size = nodeIdRanges.size();
        std::size_t current = 0;

        for (auto pair : nodeIdRanges)
        {
            ++current;

            NodeId id1;
            NodeId id2;

            expect(NodeId::TryParse(pair.first, id1)) << fatal;
            expect(NodeId::TryParse(pair.second, id2)) << fatal;

            NodeIdRange range(id1, id2);

            table.AddRange(range);

            if (current < size)
            {
                expect(!(table.AreAllRangesReceived)) << fatal;
            }
            else
            {
                expect(table.AreAllRangesReceived) << fatal;
            }
        }

        expect(table.AreAllRangesReceived) << fatal;
    }

    void Cases::OverlappedRangeTest()
    {
        NodeIdRangeTable table;

        expect(!(table.AreAllRangesReceived)) << fatal;

        NodeIdRange first(NodeId::MinNodeId, NodeId(LargeInteger(0, 90)));

        NodeIdRange third(NodeId(LargeInteger(90, 120)), NodeId::MaxNodeId);

        NodeIdRange second(first.End.IdValue - LargeInteger(0, 50), third.Begin.IdValue + LargeInteger(0, 50));

        table.AddRange(first);
        table.AddRange(third);

        NodeIdRange hole(first.End.IdValue + LargeInteger::One, third.Begin.IdValue - LargeInteger::One);

        expect(!(table.AreAllRangesReceived)) << fatal;

        for (auto range : table)
        {
            expect(range == hole) << fatal;
        }

        table.AddRange(second);

        expect(table.AreAllRangesReceived) << fatal;
    }

    void Cases::RandomTest()
    {
        NodeIdRangeTable table;

        expect(!(table.AreAllRangesReceived)) << fatal;

        int iterations = 0;

        while(!table.AreAllRangesReceived)
        {
            ++iterations;

            expect(iterations < 10000) << fatal;

            NodeId start(LargeInteger::RandomLargeInteger_());
            NodeId end(LargeInteger::RandomLargeInteger_());
            NodeIdRange range(start, end);

            table.AddRange(range);
        }
    }

    static const boost::ut::suite<"NodeIdRangeTableTestsSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "NodeIdRangeTableTestsSuite/SimpleTestFull"_test = [] { Cases().SimpleTestFull(); };
        "NodeIdRangeTableTestsSuite/SimpleTestWrap"_test = [] { Cases().SimpleTestWrap(); };
        "NodeIdRangeTableTestsSuite/SimpleTestAddPartialThenFull"_test = [] { Cases().SimpleTestAddPartialThenFull(); };
        "NodeIdRangeTableTestsSuite/BasicTest"_test = [] { Cases().BasicTest(); };
        "NodeIdRangeTableTestsSuite/DuplicateTest"_test = [] { Cases().DuplicateTest(); };
        "NodeIdRangeTableTestsSuite/WrappingRangeTest"_test = [] { Cases().WrappingRangeTest(); };
        "NodeIdRangeTableTestsSuite/FromFederationTest"_test = [] { Cases().FromFederationTest(); };
        "NodeIdRangeTableTestsSuite/OverlappedRangeTest"_test = [] { Cases().OverlappedRangeTest(); };
        "NodeIdRangeTableTestsSuite/RandomTest"_test = [] { Cases().RandomTest(); };
    };
    }
}
