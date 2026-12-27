// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceModel/federation/NodeId.h"
#include "Federation/NodeIdRange.h"

#include "Common/StringLiteral.h"

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace FederationUnitTests
{
    using namespace std;
    using namespace Common;
    using namespace Federation;

    StringLiteral TraceRangeTest("NodeIdRangeTest");

    class NodeIdRangeTests
    {
    protected:
        LargeInteger GetRangeSize(NodeIdRange const & range);
        LargeInteger GetOverlapSize(NodeIdRange const & range1, NodeIdRange const & range2);
        void TestMerge(NodeIdRange const & range1, NodeIdRange const & range2);
        void TestSubtract(NodeIdRange const & range, NodeIdRange const & exclude);
        void TestSubtractRanges(NodeIdRange const & range, vector<NodeIdRange> const & excludes);
    };

    namespace NodeIdRangeTestsSuite
    {
    struct Cases : NodeIdRangeTests
    {
        void SimpleTest();
        void MergeTest();
        void SubtractTest();
        void SubtractRangesTest();
    };

    void Cases::SimpleTest()
    {
        NodeIdRange range1(LargeInteger(0, 100), LargeInteger(0, 200));
        NodeIdRange range2(LargeInteger(0, 50), LargeInteger(0, 250));
        NodeIdRange range3(LargeInteger(0, 150), LargeInteger(0, 200));
        NodeIdRange range4(NodeIdRange::Full);
        NodeIdRange range5(LargeInteger(0, 200), LargeInteger(0, 210));
        NodeIdRange range6(LargeInteger(0, 250), LargeInteger(0, 50));
        NodeIdRange range7(LargeInteger(0, 250), LargeInteger(0, 250));

        expect(range1.Contains(range1)) << fatal;
        expect(!range1.Contains(range2)) << fatal;
        expect(range1.Contains(range3)) << fatal;
        expect(!range3.Contains(range4)) << fatal;
        expect(range4.Contains(range3)) << fatal;
        expect(range6.Contains(range7)) << fatal;

        expect(!range1.Contains(LargeInteger(0, 250))) << fatal;
        expect(!NodeIdRange::Empty.Contains(LargeInteger(0, 250))) << fatal;
        expect(range4.Contains(LargeInteger(0, 250))) << fatal;
        expect(range6.Contains(LargeInteger(0, 250))) << fatal;
        expect(range7.Contains(LargeInteger(0, 250))) << fatal;

        expect(!range1.Disjoint(range1)) << fatal;
        expect(!range1.Disjoint(range4)) << fatal;
        expect(range1.Disjoint(range6)) << fatal;
        expect(range5.Disjoint(range6)) << fatal;
        expect(!range4.Disjoint(range6)) << fatal;
        expect(!range6.Disjoint(range7)) << fatal;
        expect(range1.Disjoint(range6)) << fatal;

        expect(NodeIdRange::Empty != NodeIdRange::Full) << fatal;
        expect(NodeIdRange::Empty != NodeIdRange(NodeId(LargeInteger::One), NodeId::MinNodeId)) << fatal;
        expect(NodeIdRange::Full == NodeIdRange(NodeId(LargeInteger::One), NodeId::MinNodeId)) << fatal;
    }

    void Cases::MergeTest()
    {
        TestMerge(NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)), NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)));
        TestMerge(NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)), NodeIdRange(LargeInteger(0, 50), LargeInteger(0, 250)));
        TestMerge(NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)), NodeIdRange(LargeInteger(0, 150), LargeInteger(0, 250)));
        TestMerge(NodeIdRange(LargeInteger(0, 150), LargeInteger(0, 250)), NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)));
        TestMerge(NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)), NodeIdRange(LargeInteger(0, 150), LargeInteger(0, 200)));
        TestMerge(NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)), NodeIdRange(LargeInteger(0, 180), LargeInteger(0, 150)));
    }

    void Cases::SubtractTest()
    {
        TestSubtract(NodeIdRange::Full, NodeIdRange::Full);
        TestSubtract(NodeIdRange::Full, NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)));
        TestSubtract(NodeIdRange::Full, NodeIdRange(LargeInteger(0, 200), LargeInteger(0, 100)));

        TestSubtract(NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)), NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)));
        TestSubtract(NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)), NodeIdRange(LargeInteger(0, 50), LargeInteger(0, 70)));
        TestSubtract(NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)), NodeIdRange(LargeInteger(0, 50), LargeInteger(0, 110)));
        TestSubtract(NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)), NodeIdRange(LargeInteger(0, 50), LargeInteger(0, 210)));
        TestSubtract(NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)), NodeIdRange(LargeInteger(0, 300), LargeInteger(0, 150)));
        TestSubtract(NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)), NodeIdRange(LargeInteger(0, 150), LargeInteger(0, 160)));
        TestSubtract(NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)), NodeIdRange(LargeInteger(0, 150), LargeInteger(0, 210)));

        TestSubtract(NodeIdRange(LargeInteger(0, 200), LargeInteger(0, 100)), NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)));
        TestSubtract(NodeIdRange(LargeInteger(0, 200), LargeInteger(0, 100)), NodeIdRange(LargeInteger(0, 150), LargeInteger(0, 300)));
        TestSubtract(NodeIdRange(LargeInteger(0, 200), LargeInteger(0, 100)), NodeIdRange(LargeInteger(0, 150), LargeInteger(0, 50)));
        TestSubtract(NodeIdRange(LargeInteger(0, 200), LargeInteger(0, 100)), NodeIdRange(LargeInteger(0, 250), LargeInteger(0, 50)));
        TestSubtract(NodeIdRange(LargeInteger(0, 200), LargeInteger(0, 100)), NodeIdRange(LargeInteger(0, 250), LargeInteger(0, 100)));
    }

    void Cases::SubtractRangesTest()
    {
        vector<NodeIdRange> excludes;
        excludes.push_back(NodeIdRange::Full);

        TestSubtractRanges(NodeIdRange::Full, excludes);
        TestSubtractRanges(NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)), excludes);

        excludes.clear();
        excludes.push_back(NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)));

        TestSubtractRanges(NodeIdRange::Full, excludes);
        TestSubtractRanges(NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 200)), excludes);
        TestSubtractRanges(NodeIdRange(LargeInteger(0, 50), LargeInteger(0, 300)), excludes);
        TestSubtractRanges(NodeIdRange(LargeInteger(0, 200), LargeInteger(0, 100)), excludes);

        excludes.push_back(NodeIdRange(LargeInteger(0, 201), LargeInteger(0, 300)));
        TestSubtractRanges(NodeIdRange::Full, excludes);
        TestSubtractRanges(NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 300)), excludes);
        TestSubtractRanges(NodeIdRange(LargeInteger(0, 50), LargeInteger(0, 40)), excludes);

        excludes.push_back(NodeIdRange(LargeInteger(0, 400), LargeInteger(0, 500)));
        TestSubtractRanges(NodeIdRange::Full, excludes);
        TestSubtractRanges(NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 300)), excludes);
        TestSubtractRanges(NodeIdRange(LargeInteger(0, 100), LargeInteger(0, 500)), excludes);
        TestSubtractRanges(NodeIdRange(LargeInteger(0, 150), LargeInteger(0, 350)), excludes);
        TestSubtractRanges(NodeIdRange(LargeInteger(0, 201), LargeInteger(0, 300)), excludes);
    }

    static const boost::ut::suite<"NodeIdRangeTestsSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "NodeIdRangeTestsSuite/SimpleTest"_test = [] { Cases().SimpleTest(); };
        "NodeIdRangeTestsSuite/MergeTest"_test = [] { Cases().MergeTest(); };
        "NodeIdRangeTestsSuite/SubtractTest"_test = [] { Cases().SubtractTest(); };
        "NodeIdRangeTestsSuite/SubtractRangesTest"_test = [] { Cases().SubtractRangesTest(); };
    };
    }

    LargeInteger NodeIdRangeTests::GetRangeSize(NodeIdRange const & range)
    {
        return (range.IsFull || range.IsEmpty ? LargeInteger::Zero : range.Begin.SuccDist(range.End) + LargeInteger::One);
    }

    LargeInteger NodeIdRangeTests::GetOverlapSize(NodeIdRange const & range1, NodeIdRange const & range2)
    {
        if (range2.Contains(range1))
        {
            return GetRangeSize(range1);
        }

        if (range1.Contains(range2))
        {
            return GetRangeSize(range2);
        }

        LargeInteger result = LargeInteger::Zero;
        if (range2.Contains(range1.Begin))
        {
            result = result + range1.Begin.SuccDist(range2.End) + LargeInteger::One;
        }

        if (range2.Contains(range1.End))
        {
            result = result + range2.Begin.SuccDist(range1.End) + LargeInteger::One;
        }

        return result;
    }

    void NodeIdRangeTests::TestMerge(NodeIdRange const & range1, NodeIdRange const & range2)
    {
        NodeIdRange result = NodeIdRange::Merge(range1, range2);
        expect(result.Contains(range1)) << fatal;
        expect(result.Contains(range2)) << fatal;
        expect(GetRangeSize(result) + GetOverlapSize(range1, range2) == GetRangeSize(range1) + GetRangeSize(range2)) << fatal;
    }

    void NodeIdRangeTests::TestSubtract(NodeIdRange const & range, NodeIdRange const & exclude)
    {
        NodeIdRange range1, range2;
        range.Subtract(exclude, range1, range2);

        Trace.WriteInfo(TraceRangeTest, "Range {0} exclude {1} returned {2} and {3}",
            range, exclude, range1, range2);

        if (!range1.IsEmpty)
        {
            expect(range.Contains(range1) && exclude.Disjoint(range1)) << fatal;
            if (!range2.IsEmpty)
            {
                expect(range1.Disjoint(range2) && !range1.IsSuccAdjacent(range2) && !range1.IsPredAdjacent(range2)) << fatal;
            }
        }

        if (!range2.IsEmpty)
        {
            expect((range2.IsEmpty || range.Contains(range2)) && exclude.Disjoint(range2)) << fatal;
        }

        expect(GetRangeSize(range) == GetOverlapSize(range, exclude) + GetRangeSize(range1) + GetRangeSize(range2)) << fatal;
    }

    void NodeIdRangeTests::TestSubtractRanges(NodeIdRange const & range, vector<NodeIdRange> const & excludes)
    {
        vector<NodeIdRange> result;

        range.Subtract(excludes, result);
        Trace.WriteInfo(TraceRangeTest, "Range {0} exclude {1} returned {2}",
            range, excludes, result);

        LargeInteger overlapSize = LargeInteger::Zero;
        for (size_t i = 0; i < result.size(); i++)
        {
            expect(!result[i].IsEmpty) << fatal;
            expect(range.Contains(result[i])) << fatal;

            for (size_t j = 0; j < excludes.size(); j++)
            {
                expect(result[i].Disjoint(excludes[j])) << fatal;
            }

            overlapSize = overlapSize + GetOverlapSize(range, result[i]);
        }

        for (size_t i = 0; i + 1 < result.size(); i++)
        {
            for (size_t j = i + 1; j < result.size(); j++)
            {
                expect(result[i].Disjoint(result[j])) << fatal;
            }
        }

        for (size_t i = 0; i < excludes.size(); i++)
        {
            overlapSize = overlapSize + GetOverlapSize(range, excludes[i]);
        }

        expect(GetRangeSize(range) == overlapSize) << fatal;
    }
}
