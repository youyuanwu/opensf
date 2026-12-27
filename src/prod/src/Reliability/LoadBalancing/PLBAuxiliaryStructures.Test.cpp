// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <functional>
#include "Common/ErrorCode.h"
#include "Common/IntegerTypes.h"
#include "Common/macro.h"
#include "AccumulatorWithMinMax.h"
#include "DynamicBitSet.h"
#include "ServiceModel/federation/NodeIdGenerator.h"

import boost.ut;
import opensf.common.formatting;

using boost::ut::expect;
using boost::ut::fatal;

namespace PlacementAndLoadBalancingUnitTest
{
    using namespace std;
    using namespace Common;
    using namespace Reliability::LoadBalancingComponent;

    // Tests for auxiliary structures in PLB (accumulators, bit sets, etc.)
    class TestAuxiliaryStructures
    {
    protected:
        void CompareSets(DynamicBitSet const& set, std::set<size_t> const& controlSet);
    };

    namespace TestAuxiliaryStructuresSuite
    {
    struct Cases : TestAuxiliaryStructures
    {
        void AccumulatorBasicTest();
        void EmptyTest();
        void DynamicBitSetBasicTest();
        void DynamicBitSetForEachTest();
    };

    void Cases::AccumulatorBasicTest()
    {
        AccumulatorWithMinMax s(false);
        Federation::NodeId id;
        Federation::NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"6e2eb710b98296decd1fb3d31b6e54df" == id.ToString()) << fatal;

        s.AddOneValue(1, 0, Federation::NodeId::MinNodeId);
        s.AddOneValue(2, 0, Federation::NodeId::MaxNodeId);
        s.AddOneValue(3, 0, id);

        expect(2.0 == s.Average) << fatal;
        expect(6.0 == s.Sum) << fatal;
        expect(14.0 == s.SquaredSum) << fatal;
        expect(1.0 == s.Min) << fatal;
        expect(3.0 == s.Max) << fatal;
        expect(Federation::NodeId::MinNodeId == s.MinNode) << fatal;
        expect(id == s.MaxNode) << fatal;

        s.AdjustOneValue(1, 3, 0, Federation::NodeId::MinNodeId);
        s.AdjustOneValue(3, 10, 0, Federation::NodeId::MinNodeId);

        expect(5.0 == s.Average) << fatal;
        expect(15.0 == s.Sum) << fatal;
        expect(113.0 == s.SquaredSum) << fatal;
        expect(10.0 == s.Max) << fatal;
    }


    void Cases::EmptyTest()
    {
        AccumulatorWithMinMax s(false);
        expect(0.0 == s.NormStdDev) << fatal;
        AccumulatorWithMinMax s2(true);
        expect(0.0 == s2.NormStdDev) << fatal;
    }

    void Cases::DynamicBitSetBasicTest()
    {
        // This set will grow
        DynamicBitSet set1(0);
        // This set will never grow
        DynamicBitSet set2(1042);

        expect(set1.Count == 0) << fatal;
        expect(set2.Count == 0) << fatal;

        // Control structures (we trust in std::set)
        std::set<size_t> controlSet;
        std::vector<size_t> elementsToRemove;

        // Random insert of 100 elements between 1 and 1000
        for (size_t count = 0; count < 100; ++count)
        {
            size_t element = (std::rand() % 1000) + 1;
            set1.Add(element);
            set2.Add(element);
            controlSet.insert(element);
            if ((std::rand() % 2) == 1)
            {
                elementsToRemove.push_back(element);
            }
        }

        CompareSets(set1, controlSet);
        CompareSets(set2, controlSet);

        // Remove elements from the set
        for (size_t element : elementsToRemove)
        {
            set1.Delete(element);
            set2.Delete(element);
            controlSet.erase(element);
        }

        CompareSets(set1, controlSet);
        CompareSets(set2, controlSet);
    }

    void Cases::DynamicBitSetForEachTest()
    {
        // This set will grow
        DynamicBitSet bitSet(0);

        // Control structures (we trust in std::set)
        std::set<size_t> controlSet;

        // Random insert of 100 elements between 1 and 1000
        for (size_t count = 0; count < 100; ++count)
        {
            size_t element = (std::rand() % 1000) + 1;
            bitSet.Add(element);
            controlSet.insert(element);
        }

        // Special case (around the edges of words in bitmap)
        bitSet.Add(31);
        bitSet.Add(32);
        bitSet.Add(63);
        bitSet.Add(64);
        controlSet.insert(31);
        controlSet.insert(32);
        controlSet.insert(63);
        controlSet.insert(64);

        std::set<size_t> forEachOutput;

        bitSet.ForEach([&forEachOutput](size_t element) -> void
        {
            // Sanity check: can't have the same element 2 times
            expect(!(forEachOutput.find(element) != forEachOutput.end())) << fatal;
            forEachOutput.insert(element);
        });

        // All sets must be the same
        CompareSets(bitSet, controlSet);
        CompareSets(bitSet, forEachOutput);
        expect(controlSet == forEachOutput) << fatal;
    }

    static const boost::ut::suite<"TestAuxiliaryStructuresSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestAuxiliaryStructuresSuite/AccumulatorBasicTest"_test = [] { Cases().AccumulatorBasicTest(); };
        "TestAuxiliaryStructuresSuite/EmptyTest"_test = [] { Cases().EmptyTest(); };
        "TestAuxiliaryStructuresSuite/DynamicBitSetBasicTest"_test = [] { Cases().DynamicBitSetBasicTest(); };
        "TestAuxiliaryStructuresSuite/DynamicBitSetForEachTest"_test = [] { Cases().DynamicBitSetForEachTest(); };
    };
    }

    void TestAuxiliaryStructures::CompareSets(DynamicBitSet const& set, std::set<size_t> const& controlSet)
    {
        expect(set.Count == controlSet.size()) << fatal;
        for (size_t element : controlSet)
        {
            expect(set.Check(element)) << fatal;
        }
    }
}
