// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FabricSerializer.h"
#include "ServiceModel/naming/NamingTypes.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace Naming
{
    using namespace Common;

    class NameRangeTupleTest
    {
    protected:
        void CheckCoveredRanges(
            std::map<NameRangeTuple, int, NameRangeTuple::LessThanComparitor> const & m,
            NameRangeTuple const & range,
            int expectedCovered);
    };

    namespace NameRangeTupleTestSuite
    {
    struct Cases : NameRangeTupleTest
    {
        void MapTest();
        void MultiMapTest();
        void EqualsTest();
        void LessThanTest();
        void PartitionInfoTypeMismatchTest();
    };

    void Cases::MapTest()
    {
        std::map<NameRangeTuple, int, NameRangeTuple::LessThanComparitor> m;
        NamingUri a(L"a");
        NameRangeTuple a1(a, PartitionKey(1));
        NameRangeTuple a2(a, PartitionKey(5));
        NameRangeTuple a3(a, PartitionKey(15));
        NameRangeTuple a4(a, PartitionKey(20));
        NamingUri b(L"b");
        NameRangeTuple b1(b, PartitionKey(1));
        NameRangeTuple b2(b, PartitionKey(2));

        m.insert(std::pair<NameRangeTuple, int>(a1, 1));
        m.insert(std::pair<NameRangeTuple, int>(a2, 3));
        m.insert(std::pair<NameRangeTuple, int>(a3, 2));
        m.insert(std::pair<NameRangeTuple, int>(a4, 6));
        m.insert(std::pair<NameRangeTuple, int>(b1, 14));
        m.insert(std::pair<NameRangeTuple, int>(b2, 0));

        CheckCoveredRanges(m, NameRangeTuple(a, PartitionInfo(3, 18)), 2);
        CheckCoveredRanges(m, NameRangeTuple(a, PartitionInfo(1, 20)), 4);
        CheckCoveredRanges(m, NameRangeTuple(a, PartitionInfo(1, 15)), 3);
        CheckCoveredRanges(m, NameRangeTuple(a, PartitionInfo(0, 21)), 4);
        CheckCoveredRanges(m, NameRangeTuple(a, PartitionInfo(18, 40)), 1);
        CheckCoveredRanges(m, NameRangeTuple(a, PartitionInfo(28, 40)), 0);

        CheckCoveredRanges(m, NameRangeTuple(b, PartitionInfo(1, 2)), 2);
        CheckCoveredRanges(m, NameRangeTuple(b, PartitionInfo(1, 10)), 2);
        CheckCoveredRanges(m, NameRangeTuple(b, PartitionInfo(5, 10)), 0);
    }

    void Cases::MultiMapTest()
    {
        std::multimap<NameRangeTuple, int, NameRangeTuple::LessThanComparitor> m;
        NamingUri a(L"a");
        NameRangeTuple a1(a, PartitionKey(1));
        NameRangeTuple a2(a, PartitionKey(2));
        NameRangeTuple a3(a, PartitionKey(3));
        NamingUri b(L"b");
        NameRangeTuple b1(b, PartitionKey(1));
        NameRangeTuple b2(b, PartitionKey(2));
        NameRangeTuple b3(b, PartitionKey(3));

        m.insert(std::pair<NameRangeTuple, int>(a1, 1));
        m.insert(std::pair<NameRangeTuple, int>(a1, 3));
        m.insert(std::pair<NameRangeTuple, int>(a1, 2));
        m.insert(std::pair<NameRangeTuple, int>(a3, 6));
        m.insert(std::pair<NameRangeTuple, int>(a2, 14));

        m.insert(std::pair<NameRangeTuple, int>(b1, 0));

        auto nameRange = m.equal_range(a1);
        std::size_t found = 0;
        for (auto it = nameRange.first; it != nameRange.second; ++it)
        {
            ++found;
        }
        expect(3u == found) << "Find tuple returns correct number of items" << fatal;

        auto nameRange2 = m.equal_range(b1);
        found = 0;
        for (auto it = nameRange2.first; it != nameRange2.second; ++it)
        {
            ++found;
        }
        expect(1u == found) << "Find tuple returns correct number of items" << fatal;

        NameRangeTuple tuple(a, PartitionInfo(0, 10));
        auto nameRange3 = m.equal_range(tuple);
        found = 0;
        for (auto it = nameRange3.first; it != nameRange3.second; ++it)
        {
            ++found;
        }
        expect(5u == found) << "Find tuple returns correct number of items" << fatal;
    }

    void Cases::EqualsTest()
    {
        NameRangeTuple::ContainsComparitor comp;
        NamingUri a(L"A");
        NamingUri b(L"B");

        NameRangeTuple a1(a, PartitionInfo(1, 1));
        NameRangeTuple a2(a, PartitionInfo(2, 2));
        NameRangeTuple b1(b, PartitionInfo(1, 1));
        NameRangeTuple b2(b, PartitionInfo(2, 2));

        expect(!(comp(a1, a2))) << fatal;
        expect(!(comp(b1, b2))) << fatal;
        expect(!(comp(a1, b1))) << fatal;
        expect(!(comp(a2, b2))) << fatal;

        
        expect(!(comp(a2, a1))) << fatal;
        expect(!(comp(b2, b1))) << fatal;
        expect(!(comp(b1, a1))) << fatal;
        expect(!(comp(b2, a2))) << fatal;

        NameRangeTuple a1_2(a, PartitionInfo(1, 2));

        expect(comp(a1, a1_2)) << fatal;
        expect(comp(a2, a1_2)) << fatal;
        expect(!(comp(b1, a1_2))) << fatal;
        expect(!(comp(b2, a1_2))) << fatal;

        expect(comp(a1_2, a1)) << fatal;
        expect(comp(a1_2, a2)) << fatal;
        expect(!(comp(a1_2, b1))) << fatal;
        expect(!(comp(a1_2, b2))) << fatal;
        
        NameRangeTuple b3(b, PartitionInfo(3, 3));
        NameRangeTuple b1_3(b, PartitionInfo(1, 3));

        expect(comp(b1, b1_3)) << fatal;
        expect(comp(b2, b1_3)) << fatal;
        expect(comp(b3, b1_3)) << fatal;
        
        expect(comp(b1_3, b1)) << fatal;
        expect(comp(b1_3, b2)) << fatal;
        expect(comp(b1_3, b3)) << fatal;
    }

    void Cases::LessThanTest()
    {
        NameRangeTuple::LessThanComparitor lessComp;
        NamingUri a(L"A");
        NamingUri b(L"B");

        NameRangeTuple a1(a, PartitionInfo(1, 10));
        NameRangeTuple a2(a, PartitionInfo(11, 20));
        NameRangeTuple a3(a, PartitionInfo(21, 30));
        NameRangeTuple b1(b, PartitionInfo(1, 10));
        NameRangeTuple b2(b, PartitionInfo(11, 20));
        NameRangeTuple b3(b, PartitionInfo(21, 30));

        expect(lessComp(a1, a2)) << fatal;
        expect(lessComp(a2, a3)) << fatal;
        expect(lessComp(b1, b2)) << fatal;
        expect(lessComp(b2, b3)) << fatal;
        
        expect(lessComp(a1, b1)) << fatal;
        expect(lessComp(a3, b1)) << fatal;
        
        expect(!(lessComp(a3, a2))) << fatal;
        expect(!(lessComp(a2, a1))) << fatal;
        expect(!(lessComp(b3, b2))) << fatal;
        expect(!(lessComp(b2, b1))) << fatal;
        
        expect(!(lessComp(b1, a1))) << fatal;
        expect(!(lessComp(b3, a1))) << fatal;

        expect(!(lessComp(a1, a1))) << fatal;
        expect(!(lessComp(a2, a2))) << fatal;
        expect(!(lessComp(b1, b1))) << fatal;
        
        NameRangeTuple a4(a, PartitionInfo(31, 45));
        NameRangeTuple a5(a, PartitionInfo(40, 50));
        NameRangeTuple a6(a, PartitionInfo(46, 49));

        expect(lessComp(a4, a6)) << fatal;
        expect(!(lessComp(a5, a6))) << fatal;
        expect(!(lessComp(a6, a5))) << fatal;
    }

    void Cases::PartitionInfoTypeMismatchTest()
    {
        NameRangeTuple::ContainsComparitor comp;
        NamingUri a(L"A");

        NameRangeTuple singleton(a, PartitionInfo());
        NameRangeTuple named(a, PartitionInfo(L"Test"));
        NameRangeTuple uniform(a, PartitionInfo(100, 200));

        expect(!(comp(singleton, named))) << fatal;
        expect(!(comp(singleton, uniform))) << fatal;
        
        expect(!(comp(named, singleton))) << fatal;
        expect(!(comp(named, uniform))) << fatal;

        expect(!(comp(uniform, singleton))) << fatal;
        expect(!(comp(uniform, named))) << fatal;
    }

    static const boost::ut::suite<"NameRangeTupleTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "NameRangeTupleTestSuite/MapTest"_test = [] { Cases().MapTest(); };
        "NameRangeTupleTestSuite/MultiMapTest"_test = [] { Cases().MultiMapTest(); };
        "NameRangeTupleTestSuite/EqualsTest"_test = [] { Cases().EqualsTest(); };
        "NameRangeTupleTestSuite/LessThanTest"_test = [] { Cases().LessThanTest(); };
        "NameRangeTupleTestSuite/PartitionInfoTypeMismatchTest"_test = [] { Cases().PartitionInfoTypeMismatchTest(); };
    };
    }
    
    void NameRangeTupleTest::CheckCoveredRanges(
        std::map<NameRangeTuple, int, NameRangeTuple::LessThanComparitor> const & m,
        NameRangeTuple const & range,
        int expectedCoveredEntries)
    {
        auto itStart = m.lower_bound(range);
        auto itEnd = m.upper_bound(range);
        
        int coveredEntries = 0;
        for (auto it = itStart; it != itEnd; ++it)
        {
            ++coveredEntries;            
        }
        
        expect(expectedCoveredEntries == coveredEntries) << "Number of covered entries is correct" << fatal;
    }
}
