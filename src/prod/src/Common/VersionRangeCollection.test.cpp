// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/VersionRangeCollection.h"
#include <cstdint>
#include <stddef.h>
#include "Common/DateTime.h"
#include "Common/Random.h"
#include "Common/Stopwatch.h"
#include "Common/StringLiteral.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
#define VERIFY(condition, debug) \
    expect(condition) << Common::formatString("{0}", wformatString("{0}", debug).c_str()) << fatal;

#define VERIFY2(condition, debug1, debug2) \
    expect(condition) << Common::formatString("{0}", wformatString("{0}, {1}", debug1, debug2).c_str()) << fatal;

#define VERIFY_RANGE_COUNT( Vrc, Count ) \
    VERIFY(Count == Vrc.VersionRanges.size(), Vrc);

#define VERIFY_RANGE( Vrc, Index, Start, End ) \
    VERIFY(Start == Vrc.VersionRanges[Index].StartVersion, Vrc); \
    VERIFY(End == Vrc.VersionRanges[Index].EndVersion, Vrc); \


    StringLiteral const TestComponent("TestVersionRangeCollection");

    class TestVersionRangeCollection
    {
    protected:
        TestVersionRangeCollection() { }

        void TestMergeRandomHelper(int interation, Random &);
        void TestMergeLargeCollectionsHelper(std::size_t count);
        void VerifyMerge(VersionRangeCollection const & baseline, VersionRangeCollection const & merged);

        static bool enablePerformanceTest;
    };

    bool TestVersionRangeCollection::enablePerformanceTest = false;

    namespace TestVersionRangeCollectionSuite
    {
    struct Cases : TestVersionRangeCollection
    {
        void TestConstruction();
        void TestAddAndRemove();
        void TestOptimizedRemove();
        void TestOptimizedRemovePerformance();
        void TestContains();
        void TestRemoveExact();
        void TestMerge();
        void TestSplit();
        void TestSplitRandom();
        void TestMergeRandom();
        void TestOptimizedMergePerformance();
    };

    void Cases::TestConstruction()
    {
        VersionRangeCollection vrc;

        // Test default constructor.
        vrc = VersionRangeCollection();

        expect(vrc.IsEmpty) << fatal;

        // Test construction with a single VersionRange.
        std::int64_t startVersion = 5;
        std::int64_t endVersion = 15;
        vrc = VersionRangeCollection(5, 15);

        expect(1u == vrc.VersionRanges.size()) << fatal;
        expect(startVersion == vrc.VersionRanges[0].StartVersion) << fatal;
        expect(endVersion == vrc.VersionRanges[0].EndVersion) << fatal;

        // Test copy constructor.
        VersionRangeCollection vrcCopy(vrc);

        expect(vrcCopy.VersionRanges.size() == vrc.VersionRanges.size()) << fatal;
        expect(vrcCopy.VersionRanges[0].StartVersion == vrc.VersionRanges[0].StartVersion) << fatal;
        expect(vrcCopy.VersionRanges[0].EndVersion == vrc.VersionRanges[0].EndVersion) << fatal;
    }

    void Cases::TestAddAndRemove()
    {
        VersionRangeCollection vrc1 = VersionRangeCollection();

        expect(vrc1.Add(VersionRange(10, 15))) << fatal;
        expect(vrc1.Add(VersionRange(0, 5))) << fatal;
        expect(vrc1.Add(VersionRange(3, 12))) << fatal;
        expect(vrc1.Add(VersionRange(20, 50))) << fatal;

        expect(2u == vrc1.VersionRanges.size()) << fatal;
        expect(0 == vrc1.VersionRanges[0].StartVersion) << fatal;
        expect(15 == vrc1.VersionRanges[0].EndVersion) << fatal;
        expect(20 == vrc1.VersionRanges[1].StartVersion) << fatal;
        expect(50 == vrc1.VersionRanges[1].EndVersion) << fatal;

        VersionRangeCollection vrc2 = VersionRangeCollection(40, 80);
        
        expect(vrc2.Test_Add(VersionRangeCollection(vrc1))) << fatal;

        expect(2u == vrc2.VersionRanges.size()) << fatal;
        expect(0 == vrc2.VersionRanges[0].StartVersion) << fatal;
        expect(15 == vrc2.VersionRanges[0].EndVersion) << fatal;
        expect(20 == vrc2.VersionRanges[1].StartVersion) << fatal;
        expect(80 == vrc2.VersionRanges[1].EndVersion) << fatal;

        vrc2.Remove(vrc1);

        expect(1u == vrc2.VersionRanges.size()) << fatal;
        expect(50 == vrc2.VersionRanges[0].StartVersion) << fatal;
        expect(80 == vrc2.VersionRanges[0].EndVersion) << fatal;

        vrc2.Remove(VersionRange(40, 80));

        expect(vrc2.IsEmpty) << fatal;
    }

    void Cases::TestOptimizedRemove()
    {
        VersionRangeCollection vrc1;
        VersionRangeCollection vrc2;

        // empty ranges

        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 0);

        vrc2.AddRange(0, 1);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 0);

        vrc1.AddRange(0, 1);
        vrc2.Clear();
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 1);
        VERIFY_RANGE(vrc1, 0, 0, 1);

        // remove self

        vrc1.Remove(vrc1);
        VERIFY_RANGE_COUNT(vrc1, 0);

        // single version
        
        vrc1.AddRange(0, 1);
        vrc2.AddRange(-1, 0);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 1);
        VERIFY_RANGE(vrc1, 0, 0, 1);

        vrc2.Clear();
        vrc2.AddRange(1, 2);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 1);
        VERIFY_RANGE(vrc1, 0, 0, 1);

        vrc2.Clear();
        vrc2.AddRange(-1, 1);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 0);

        vrc1.AddRange(0, 1);
        vrc2.Clear();
        vrc2.AddRange(0, 2);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 0);

        vrc1.AddRange(0, 1);
        vrc2.Clear();
        vrc2.AddRange(0, 1);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 0);

        // single range 2 versions
        
        vrc1.AddRange(0, 2);
        vrc2.Clear();
        vrc2.AddRange(-1, 1);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 1);
        VERIFY_RANGE(vrc1, 0, 1, 2);

        vrc1.AddRange(0, 2);
        vrc2.Clear();
        vrc2.AddRange(-1, 2);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 0);

        vrc1.AddRange(0, 2);
        vrc2.Clear();
        vrc2.AddRange(-1, 3);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 0);

        vrc1.AddRange(0, 2);
        vrc2.Clear();
        vrc2.AddRange(0, 3);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 0);

        vrc1.AddRange(0, 2);
        vrc2.Clear();
        vrc2.AddRange(1, 3);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 1);
        VERIFY_RANGE(vrc1, 0, 0, 1);

        vrc1.AddRange(0, 2);
        vrc2.Clear();
        vrc2.AddRange(2, 3);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 1);
        VERIFY_RANGE(vrc1, 0, 0, 2);

        // single range 3 versions
        
        vrc1.AddRange(0, 3);
        vrc2.Clear();
        vrc2.AddRange(0, 1);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 1);
        VERIFY_RANGE(vrc1, 0, 1, 3);

        vrc1.AddRange(0, 3);
        vrc2.Clear();
        vrc2.AddRange(0, 2);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 1);
        VERIFY_RANGE(vrc1, 0, 2, 3);

        vrc1.AddRange(0, 3);
        vrc2.Clear();
        vrc2.AddRange(0, 3);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 0);

        vrc1.AddRange(0, 3);
        vrc2.Clear();
        vrc2.AddRange(1, 3);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 1);
        VERIFY_RANGE(vrc1, 0, 0, 1);

        vrc1.AddRange(0, 3);
        vrc2.Clear();
        vrc2.AddRange(2, 3);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 1);
        VERIFY_RANGE(vrc1, 0, 0, 2);

        vrc1.AddRange(0, 3);
        vrc2.Clear();
        vrc2.AddRange(1, 2);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 1);
        VERIFY_RANGE(vrc1, 1, 2, 3);

        // single range 4 versions

        vrc1.AddRange(0, 4);
        vrc2.Clear();
        vrc2.AddRange(0, 1);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 1);
        VERIFY_RANGE(vrc1, 0, 1, 4);

        vrc1.AddRange(0, 4);
        vrc2.Clear();
        vrc2.AddRange(0, 2);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 1);
        VERIFY_RANGE(vrc1, 0, 2, 4);

        vrc1.AddRange(0, 4);
        vrc2.Clear();
        vrc2.AddRange(0, 3);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 1);
        VERIFY_RANGE(vrc1, 0, 3, 4);

        vrc1.AddRange(0, 4);
        vrc2.Clear();
        vrc2.AddRange(0, 4);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 0);

        vrc1.AddRange(0, 4);
        vrc2.Clear();
        vrc2.AddRange(1, 4);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 1);
        VERIFY_RANGE(vrc1, 0, 0, 1);

        vrc1.AddRange(0, 4);
        vrc2.Clear();
        vrc2.AddRange(2, 4);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 1);
        VERIFY_RANGE(vrc1, 0, 0, 2);

        vrc1.AddRange(0, 4);
        vrc2.Clear();
        vrc2.AddRange(3, 4);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 1);
        VERIFY_RANGE(vrc1, 0, 0, 3);

        vrc1.AddRange(0, 4);
        vrc2.Clear();
        vrc2.AddRange(1, 2);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 1);
        VERIFY_RANGE(vrc1, 1, 2, 4);

        vrc1.AddRange(0, 4);
        vrc2.Clear();
        vrc2.AddRange(2, 3);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 2);
        VERIFY_RANGE(vrc1, 1, 3, 4);

        vrc1.AddRange(0, 4);
        vrc2.Clear();
        vrc2.AddRange(1, 3);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 1);
        VERIFY_RANGE(vrc1, 1, 3, 4);

        vrc1.AddRange(0, 4);
        vrc2.Clear();
        vrc2.AddRange(0, 1);
        vrc2.AddRange(2, 3);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 1, 2);
        VERIFY_RANGE(vrc1, 1, 3, 4);
        
        vrc1.AddRange(0, 4);
        vrc2.Clear();
        vrc2.AddRange(1, 2);
        vrc2.AddRange(3, 4);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 1);
        VERIFY_RANGE(vrc1, 1, 2, 3);

        // single range 5 versions

        vrc1.AddRange(0, 5);
        vrc2.Clear();
        vrc2.AddRange(1, 4);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 1);
        VERIFY_RANGE(vrc1, 1, 4, 5);

        vrc1.AddRange(0, 5);
        vrc2.Clear();
        vrc2.AddRange(2, 3);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 2);
        VERIFY_RANGE(vrc1, 1, 3, 5);

        vrc1.AddRange(0, 5);
        vrc2.Clear();
        vrc2.AddRange(0, 1);
        vrc2.AddRange(2, 3);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 1, 2);
        VERIFY_RANGE(vrc1, 1, 3, 5);

        vrc1.AddRange(0, 5);
        vrc2.Clear();
        vrc2.AddRange(0, 1);
        vrc2.AddRange(3, 4);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 1, 3);
        VERIFY_RANGE(vrc1, 1, 4, 5);

        vrc1.AddRange(0, 5);
        vrc2.Clear();
        vrc2.AddRange(1, 2);
        vrc2.AddRange(4, 5);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 1);
        VERIFY_RANGE(vrc1, 1, 2, 4);

        vrc1.AddRange(0, 5);
        vrc2.Clear();
        vrc2.AddRange(2, 3);
        vrc2.AddRange(4, 5);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 2);
        VERIFY_RANGE(vrc1, 1, 3, 4);

        vrc1.AddRange(0, 5);
        vrc2.Clear();
        vrc2.AddRange(1, 4);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 1);
        VERIFY_RANGE(vrc1, 1, 4, 5);

        vrc1.AddRange(0, 5);
        vrc2.Clear();
        vrc2.AddRange(1, 2);
        vrc2.AddRange(3, 4);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 3);
        VERIFY_RANGE(vrc1, 0, 0, 1);
        VERIFY_RANGE(vrc1, 1, 2, 3);
        VERIFY_RANGE(vrc1, 2, 4, 5);

        // single range 7 versions

        vrc1.AddRange(0, 7);
        vrc2.Clear();
        vrc2.AddRange(1, 2);
        vrc2.AddRange(3, 4);
        vrc2.AddRange(5, 6);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 4);
        VERIFY_RANGE(vrc1, 0, 0, 1);
        VERIFY_RANGE(vrc1, 1, 2, 3);
        VERIFY_RANGE(vrc1, 2, 4, 5);
        VERIFY_RANGE(vrc1, 3, 6, 7);

        // two ranges, single range remove

        vrc1.AddRange(0, 5);
        vrc1.AddRange(6, 11);
        vrc2.Clear();
        vrc2.AddRange(0, 1);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 1, 5);
        VERIFY_RANGE(vrc1, 1, 6, 11);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(6, 11);
        vrc2.Clear();
        vrc2.AddRange(0, 5);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 1);
        VERIFY_RANGE(vrc1, 0, 6, 11);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(6, 11);
        vrc2.Clear();
        vrc2.AddRange(4, 5);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 4);
        VERIFY_RANGE(vrc1, 1, 6, 11);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(6, 11);
        vrc2.Clear();
        vrc2.AddRange(6, 7);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 5);
        VERIFY_RANGE(vrc1, 1, 7, 11);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(6, 11);
        vrc2.Clear();
        vrc2.AddRange(6, 11);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 1);
        VERIFY_RANGE(vrc1, 0, 0, 5);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(6, 11);
        vrc2.Clear();
        vrc2.AddRange(10, 11);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 5);
        VERIFY_RANGE(vrc1, 1, 6, 10);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(6, 11);
        vrc2.Clear();
        vrc2.AddRange(1, 4);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 3);
        VERIFY_RANGE(vrc1, 0, 0, 1);
        VERIFY_RANGE(vrc1, 1, 4, 5);
        VERIFY_RANGE(vrc1, 2, 6, 11);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(6, 11);
        vrc2.Clear();
        vrc2.AddRange(7, 10);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 3);
        VERIFY_RANGE(vrc1, 0, 0, 5);
        VERIFY_RANGE(vrc1, 1, 6, 7);
        VERIFY_RANGE(vrc1, 2, 10, 11);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(6, 11);
        vrc2.Clear();
        vrc2.AddRange(4, 7);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 4);
        VERIFY_RANGE(vrc1, 1, 7, 11);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(6, 11);
        vrc2.Clear();
        vrc2.AddRange(2, 9);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 2);
        VERIFY_RANGE(vrc1, 1, 9, 11);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(6, 11);
        vrc2.Clear();
        vrc2.AddRange(1, 10);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 1);
        VERIFY_RANGE(vrc1, 1, 10, 11);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(6, 11);
        vrc2.Clear();
        vrc2.AddRange(0, 11);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 0);

        // two ranges, two range remove

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc2.Clear();
        vrc2.AddRange(-3, -2);
        vrc2.AddRange(-1, 0);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 5);
        VERIFY_RANGE(vrc1, 1, 8, 13);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc2.Clear();
        vrc2.AddRange(13, 14);
        vrc2.AddRange(15, 16);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 5);
        VERIFY_RANGE(vrc1, 1, 8, 13);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc2.Clear();
        vrc2.AddRange(5, 6);
        vrc2.AddRange(7, 8);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 5);
        VERIFY_RANGE(vrc1, 1, 8, 13);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc2.Clear();
        vrc2.AddRange(1, 2);
        vrc2.AddRange(3, 4);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 4);
        VERIFY_RANGE(vrc1, 0, 0, 1);
        VERIFY_RANGE(vrc1, 1, 2, 3);
        VERIFY_RANGE(vrc1, 2, 4, 5);
        VERIFY_RANGE(vrc1, 3, 8, 13);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc2.Clear();
        vrc2.AddRange(9, 10);
        vrc2.AddRange(11, 12);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 4);
        VERIFY_RANGE(vrc1, 0, 0, 5);
        VERIFY_RANGE(vrc1, 1, 8, 9);
        VERIFY_RANGE(vrc1, 2, 10, 11);
        VERIFY_RANGE(vrc1, 3, 12, 13);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc2.Clear();
        vrc2.AddRange(0, 2);
        vrc2.AddRange(8, 10);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 2, 5);
        VERIFY_RANGE(vrc1, 1, 10, 13);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc2.Clear();
        vrc2.AddRange(3, 5);
        vrc2.AddRange(11, 13);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 3);
        VERIFY_RANGE(vrc1, 1, 8, 11);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc2.Clear();
        vrc2.AddRange(3, 10);
        vrc2.AddRange(12, 13);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 3);
        VERIFY_RANGE(vrc1, 1, 10, 12);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc2.Clear();
        vrc2.AddRange(0, 1);
        vrc2.AddRange(3, 10);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 1, 3);
        VERIFY_RANGE(vrc1, 1, 10, 13);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc2.Clear();
        vrc2.AddRange(0, 13);
        vrc2.AddRange(14, 15);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 0);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc2.Clear();
        vrc2.AddRange(-2, -1);
        vrc2.AddRange(0, 13);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 0);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc2.Clear();
        vrc2.AddRange(-1, 6);
        vrc2.AddRange(7, 14);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 0);

        // three ranges, single range remove

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc1.AddRange(16, 21);
        vrc2.Clear();
        vrc2.AddRange(8, 9);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 3);
        VERIFY_RANGE(vrc1, 0, 0, 5);
        VERIFY_RANGE(vrc1, 1, 9, 13);
        VERIFY_RANGE(vrc1, 2, 16, 21);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc1.AddRange(16, 21);
        vrc2.Clear();
        vrc2.AddRange(12, 13);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 3);
        VERIFY_RANGE(vrc1, 0, 0, 5);
        VERIFY_RANGE(vrc1, 1, 8, 12);
        VERIFY_RANGE(vrc1, 2, 16, 21);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc1.AddRange(16, 21);
        vrc2.Clear();
        vrc2.AddRange(8, 13);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 5);
        VERIFY_RANGE(vrc1, 1, 16, 21);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc1.AddRange(16, 21);
        vrc2.Clear();
        vrc2.AddRange(4, 17);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 2);
        VERIFY_RANGE(vrc1, 0, 0, 4);
        VERIFY_RANGE(vrc1, 1, 17, 21);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc1.AddRange(16, 21);
        vrc2.Clear();
        vrc2.AddRange(0, 21);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 0);

        // three ranges, three range remove

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc1.AddRange(16, 21);
        vrc2.Clear();
        vrc2.AddRange(0, 2);
        vrc2.AddRange(3, 10);
        vrc2.AddRange(11, 18);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 3);
        VERIFY_RANGE(vrc1, 0, 2, 3);
        VERIFY_RANGE(vrc1, 1, 10, 11);
        VERIFY_RANGE(vrc1, 2, 18, 21);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc1.AddRange(16, 21);
        vrc2.Clear();
        vrc2.AddRange(3, 10);
        vrc2.AddRange(11, 18);
        vrc2.AddRange(19, 21);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 3);
        VERIFY_RANGE(vrc1, 0, 0, 3);
        VERIFY_RANGE(vrc1, 1, 10, 11);
        VERIFY_RANGE(vrc1, 2, 18, 19);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc1.AddRange(16, 21);
        vrc2.Clear();
        vrc2.AddRange(2, 3);
        vrc2.AddRange(10, 11);
        vrc2.AddRange(18, 19);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 6);
        VERIFY_RANGE(vrc1, 0, 0, 2);
        VERIFY_RANGE(vrc1, 1, 3, 5);
        VERIFY_RANGE(vrc1, 2, 8, 10);
        VERIFY_RANGE(vrc1, 3, 11, 13);
        VERIFY_RANGE(vrc1, 4, 16, 18);
        VERIFY_RANGE(vrc1, 5, 19, 21);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc1.AddRange(16, 21);
        vrc2.Clear();
        vrc2.AddRange(-1, 0);
        vrc2.AddRange(5, 7);
        vrc2.AddRange(13, 15);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 3);
        VERIFY_RANGE(vrc1, 0, 0, 5);
        VERIFY_RANGE(vrc1, 1, 8, 13);
        VERIFY_RANGE(vrc1, 2, 16, 21);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc1.AddRange(16, 21);
        vrc2.Clear();
        vrc2.AddRange(5, 7);
        vrc2.AddRange(13, 15);
        vrc2.AddRange(21, 22);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 3);
        VERIFY_RANGE(vrc1, 0, 0, 5);
        VERIFY_RANGE(vrc1, 1, 8, 13);
        VERIFY_RANGE(vrc1, 2, 16, 21);

        vrc1.AddRange(0, 5);
        vrc1.AddRange(8, 13);
        vrc1.AddRange(16, 21);
        vrc2.Clear();
        vrc2.AddRange(0, 5);
        vrc2.AddRange(8, 13);
        vrc2.AddRange(16, 21);
        vrc1.Remove(vrc2);
        VERIFY_RANGE_COUNT(vrc1, 0);
    }

    void Cases::TestOptimizedRemovePerformance()
    {
        if (!TestVersionRangeCollection::enablePerformanceTest) 
        { 
            Trace.WriteInfo(TestComponent, "*** TestOptimizedRemovePerformance disabled");
            return; 
        }

        Stopwatch stopwatch;
        VersionRangeCollection vrc1;
        VersionRangeCollection vrc2;

        VersionRangeCollection vrcOptimized;
        VersionRangeCollection vrcOrig;

        std::size_t count = 100000;

        for (auto ix=0; ix<count; ix += 5)
        {
            vrc1.AddRange(ix, ix + 4);
            vrc2.AddRange(ix + 1, ix + 2);
        }

        stopwatch.Restart();
        vrc1.Remove(vrc2);
        stopwatch.Stop();
        vrcOptimized = vrc1;

        Trace.WriteInfo(TestComponent, "*** Optimized = {0} ({1})", stopwatch.Elapsed, vrc1.VersionRanges.size());

        for (auto ix=0; ix<count; ix += 5)
        {
            vrc1.AddRange(ix, ix + 4);
            vrc2.AddRange(ix + 1, ix + 2);
        }

        stopwatch.Restart();
        vrc1.Test_Remove(vrc2);
        stopwatch.Stop();
        vrcOrig = vrc1;

        Trace.WriteInfo(TestComponent, "*** Orig = {0} ({1})", stopwatch.Elapsed, vrc1.VersionRanges.size());

        VERIFY(vrcOptimized == vrcOrig, wformatString("optimized={0} orig={1}", vrcOptimized.VersionRanges.size(), vrcOrig.VersionRanges.size()));
    }

    void Cases::TestContains()
    {
        VersionRangeCollection vrc;

        expect(!(vrc.Contains(-1))) << fatal;
        expect(!(vrc.Contains(0))) << fatal;
        expect(!(vrc.Contains(1))) << fatal;

        expect(vrc.Add(VersionRange(0, 1))) << fatal;

        expect(!(vrc.Contains(-1))) << fatal;
        expect(vrc.Contains(0)) << fatal;
        expect(!(vrc.Contains(1))) << fatal;

        expect(vrc.Add(VersionRange(2, 3))) << fatal;

        expect(!(vrc.Contains(-1))) << fatal;
        expect(vrc.Contains(0)) << fatal;
        expect(!(vrc.Contains(1))) << fatal;
        expect(vrc.Contains(2)) << fatal;
        expect(!(vrc.Contains(3))) << fatal;

        expect(vrc.Add(VersionRange(1, 2))) << fatal;

        expect(!(vrc.Contains(-1))) << fatal;
        expect(vrc.Contains(0)) << fatal;
        expect(vrc.Contains(1)) << fatal;
        expect(vrc.Contains(2)) << fatal;
        expect(!(vrc.Contains(3))) << fatal;

        expect(vrc.Add(VersionRange(-2, -1))) << fatal;

        expect(!(vrc.Contains(-3))) << fatal;
        expect(vrc.Contains(-2)) << fatal;
        expect(!(vrc.Contains(-1))) << fatal;
        expect(vrc.Contains(0)) << fatal;
        expect(vrc.Contains(1)) << fatal;
        expect(vrc.Contains(2)) << fatal;
        expect(!(vrc.Contains(3))) << fatal;

        expect(vrc.Add(VersionRange(-3, -2))) << fatal;

        expect(!(vrc.Contains(-4))) << fatal;
        expect(vrc.Contains(-3)) << fatal;
        expect(vrc.Contains(-2)) << fatal;
        expect(!(vrc.Contains(-1))) << fatal;
        expect(vrc.Contains(0)) << fatal;
        expect(vrc.Contains(1)) << fatal;
        expect(vrc.Contains(2)) << fatal;
        expect(!(vrc.Contains(3))) << fatal;

        expect(vrc.Add(VersionRange(-5, -4))) << fatal;

        expect(!(vrc.Contains(-6))) << fatal;
        expect(vrc.Contains(-5)) << fatal;
        expect(!(vrc.Contains(-4))) << fatal;
        expect(vrc.Contains(-3)) << fatal;
        expect(vrc.Contains(-2)) << fatal;
        expect(!(vrc.Contains(-1))) << fatal;
        expect(vrc.Contains(0)) << fatal;
        expect(vrc.Contains(1)) << fatal;
        expect(vrc.Contains(2)) << fatal;
        expect(!(vrc.Contains(3))) << fatal;

        expect(vrc.Add(VersionRange(4, 5))) << fatal;

        expect(!(vrc.Contains(-6))) << fatal;
        expect(vrc.Contains(-5)) << fatal;
        expect(!(vrc.Contains(-4))) << fatal;
        expect(vrc.Contains(-3)) << fatal;
        expect(vrc.Contains(-2)) << fatal;
        expect(!(vrc.Contains(-1))) << fatal;
        expect(vrc.Contains(0)) << fatal;
        expect(vrc.Contains(1)) << fatal;
        expect(vrc.Contains(2)) << fatal;
        expect(!(vrc.Contains(3))) << fatal;
        expect(vrc.Contains(4)) << fatal;
        expect(!(vrc.Contains(5))) << fatal;

        expect(vrc.Add(VersionRange(6, 8))) << fatal;

        expect(!(vrc.Contains(-6))) << fatal;
        expect(vrc.Contains(-5)) << fatal;
        expect(!(vrc.Contains(-4))) << fatal;
        expect(vrc.Contains(-3)) << fatal;
        expect(vrc.Contains(-2)) << fatal;
        expect(!(vrc.Contains(-1))) << fatal;
        expect(vrc.Contains(0)) << fatal;
        expect(vrc.Contains(1)) << fatal;
        expect(vrc.Contains(2)) << fatal;
        expect(!(vrc.Contains(3))) << fatal;
        expect(vrc.Contains(4)) << fatal;
        expect(!(vrc.Contains(5))) << fatal;
        expect(vrc.Contains(6)) << fatal;
        expect(vrc.Contains(7)) << fatal;
        expect(!(vrc.Contains(8))) << fatal;

        expect(vrc.Add(VersionRange(10, 12))) << fatal;

        expect(!(vrc.Contains(-6))) << fatal;
        expect(vrc.Contains(-5)) << fatal;
        expect(!(vrc.Contains(-4))) << fatal;
        expect(vrc.Contains(-3)) << fatal;
        expect(vrc.Contains(-2)) << fatal;
        expect(!(vrc.Contains(-1))) << fatal;
        expect(vrc.Contains(0)) << fatal;
        expect(vrc.Contains(1)) << fatal;
        expect(vrc.Contains(2)) << fatal;
        expect(!(vrc.Contains(3))) << fatal;
        expect(vrc.Contains(4)) << fatal;
        expect(!(vrc.Contains(5))) << fatal;
        expect(vrc.Contains(6)) << fatal;
        expect(vrc.Contains(7)) << fatal;
        expect(!(vrc.Contains(8))) << fatal;
        expect(!(vrc.Contains(9))) << fatal;
        expect(vrc.Contains(10)) << fatal;
        expect(vrc.Contains(11)) << fatal;
        expect(!(vrc.Contains(12))) << fatal;

        expect(vrc.Add(VersionRange(15, 16))) << fatal;

        expect(!(vrc.Contains(-6))) << fatal;
        expect(vrc.Contains(-5)) << fatal;
        expect(!(vrc.Contains(-4))) << fatal;
        expect(vrc.Contains(-3)) << fatal;
        expect(vrc.Contains(-2)) << fatal;
        expect(!(vrc.Contains(-1))) << fatal;
        expect(vrc.Contains(0)) << fatal;
        expect(vrc.Contains(1)) << fatal;
        expect(vrc.Contains(2)) << fatal;
        expect(!(vrc.Contains(3))) << fatal;
        expect(vrc.Contains(4)) << fatal;
        expect(!(vrc.Contains(5))) << fatal;
        expect(vrc.Contains(6)) << fatal;
        expect(vrc.Contains(7)) << fatal;
        expect(!(vrc.Contains(8))) << fatal;
        expect(!(vrc.Contains(9))) << fatal;
        expect(vrc.Contains(10)) << fatal;
        expect(vrc.Contains(11)) << fatal;
        expect(!(vrc.Contains(12))) << fatal;
        expect(!(vrc.Contains(13))) << fatal;
        expect(!(vrc.Contains(14))) << fatal;
        expect(vrc.Contains(15)) << fatal;
        expect(!(vrc.Contains(16))) << fatal;

        expect(vrc.Add(VersionRange(2, 6))) << fatal;

        expect(!(vrc.Contains(-6))) << fatal;
        expect(vrc.Contains(-5)) << fatal;
        expect(!(vrc.Contains(-4))) << fatal;
        expect(vrc.Contains(-3)) << fatal;
        expect(vrc.Contains(-2)) << fatal;
        expect(!(vrc.Contains(-1))) << fatal;
        expect(vrc.Contains(0)) << fatal;
        expect(vrc.Contains(1)) << fatal;
        expect(vrc.Contains(2)) << fatal;
        expect(vrc.Contains(3)) << fatal;
        expect(vrc.Contains(4)) << fatal;
        expect(vrc.Contains(5)) << fatal;
        expect(vrc.Contains(6)) << fatal;
        expect(vrc.Contains(7)) << fatal;
        expect(!(vrc.Contains(8))) << fatal;
        expect(!(vrc.Contains(9))) << fatal;
        expect(vrc.Contains(10)) << fatal;
        expect(vrc.Contains(11)) << fatal;
        expect(!(vrc.Contains(12))) << fatal;
        expect(!(vrc.Contains(13))) << fatal;
        expect(!(vrc.Contains(14))) << fatal;
        expect(vrc.Contains(15)) << fatal;
        expect(!(vrc.Contains(16))) << fatal;

        expect(vrc.Add(VersionRange(-4, -2))) << fatal;

        expect(!(vrc.Contains(-6))) << fatal;
        expect(vrc.Contains(-5)) << fatal;
        expect(vrc.Contains(-4)) << fatal;
        expect(vrc.Contains(-3)) << fatal;
        expect(vrc.Contains(-2)) << fatal;
        expect(!(vrc.Contains(-1))) << fatal;
        expect(vrc.Contains(0)) << fatal;
        expect(vrc.Contains(1)) << fatal;
        expect(vrc.Contains(2)) << fatal;
        expect(vrc.Contains(3)) << fatal;
        expect(vrc.Contains(4)) << fatal;
        expect(vrc.Contains(5)) << fatal;
        expect(vrc.Contains(6)) << fatal;
        expect(vrc.Contains(7)) << fatal;
        expect(!(vrc.Contains(8))) << fatal;
        expect(!(vrc.Contains(9))) << fatal;
        expect(vrc.Contains(10)) << fatal;
        expect(vrc.Contains(11)) << fatal;
        expect(!(vrc.Contains(12))) << fatal;
        expect(!(vrc.Contains(13))) << fatal;
        expect(!(vrc.Contains(14))) << fatal;
        expect(vrc.Contains(15)) << fatal;
        expect(!(vrc.Contains(16))) << fatal;

        expect(vrc.Add(VersionRange(5, 11))) << fatal;

        expect(!(vrc.Contains(-6))) << fatal;
        expect(vrc.Contains(-5)) << fatal;
        expect(vrc.Contains(-4)) << fatal;
        expect(vrc.Contains(-3)) << fatal;
        expect(vrc.Contains(-2)) << fatal;
        expect(!(vrc.Contains(-1))) << fatal;
        expect(vrc.Contains(0)) << fatal;
        expect(vrc.Contains(1)) << fatal;
        expect(vrc.Contains(2)) << fatal;
        expect(vrc.Contains(3)) << fatal;
        expect(vrc.Contains(4)) << fatal;
        expect(vrc.Contains(5)) << fatal;
        expect(vrc.Contains(6)) << fatal;
        expect(vrc.Contains(7)) << fatal;
        expect(vrc.Contains(8)) << fatal;
        expect(vrc.Contains(9)) << fatal;
        expect(vrc.Contains(10)) << fatal;
        expect(vrc.Contains(11)) << fatal;
        expect(!(vrc.Contains(12))) << fatal;
        expect(!(vrc.Contains(13))) << fatal;
        expect(!(vrc.Contains(14))) << fatal;
        expect(vrc.Contains(15)) << fatal;
        expect(!(vrc.Contains(16))) << fatal;

        expect(vrc.Add(VersionRange(std::numeric_limits<std::int64_t>::max()-1, std::numeric_limits<std::int64_t>::max()))) << fatal;

        expect(!(vrc.Contains(-6))) << fatal;
        expect(vrc.Contains(-5)) << fatal;
        expect(vrc.Contains(-4)) << fatal;
        expect(vrc.Contains(-3)) << fatal;
        expect(vrc.Contains(-2)) << fatal;
        expect(!(vrc.Contains(-1))) << fatal;
        expect(vrc.Contains(0)) << fatal;
        expect(vrc.Contains(1)) << fatal;
        expect(vrc.Contains(2)) << fatal;
        expect(vrc.Contains(3)) << fatal;
        expect(vrc.Contains(4)) << fatal;
        expect(vrc.Contains(5)) << fatal;
        expect(vrc.Contains(6)) << fatal;
        expect(vrc.Contains(7)) << fatal;
        expect(vrc.Contains(8)) << fatal;
        expect(vrc.Contains(9)) << fatal;
        expect(vrc.Contains(10)) << fatal;
        expect(vrc.Contains(11)) << fatal;
        expect(!(vrc.Contains(12))) << fatal;
        expect(!(vrc.Contains(13))) << fatal;
        expect(!(vrc.Contains(14))) << fatal;
        expect(vrc.Contains(15)) << fatal;
        expect(!(vrc.Contains(16))) << fatal;
        expect(!(vrc.Contains(std::numeric_limits<std::int64_t>::max() - 2))) << fatal;
        expect(vrc.Contains(std::numeric_limits<std::int64_t>::max() - 1)) << fatal;
        expect(!(vrc.Contains(std::numeric_limits<std::int64_t>::max()))) << fatal;

        vrc.Remove(VersionRange(3, 6));

        expect(!(vrc.Contains(-6))) << fatal;
        expect(vrc.Contains(-5)) << fatal;
        expect(vrc.Contains(-4)) << fatal;
        expect(vrc.Contains(-3)) << fatal;
        expect(vrc.Contains(-2)) << fatal;
        expect(!(vrc.Contains(-1))) << fatal;
        expect(vrc.Contains(0)) << fatal;
        expect(vrc.Contains(1)) << fatal;
        expect(vrc.Contains(2)) << fatal;
        expect(!(vrc.Contains(3))) << fatal;
        expect(!(vrc.Contains(4))) << fatal;
        expect(!(vrc.Contains(5))) << fatal;
        expect(vrc.Contains(6)) << fatal;
        expect(vrc.Contains(7)) << fatal;
        expect(vrc.Contains(8)) << fatal;
        expect(vrc.Contains(9)) << fatal;
        expect(vrc.Contains(10)) << fatal;
        expect(vrc.Contains(11)) << fatal;
        expect(!(vrc.Contains(12))) << fatal;
        expect(!(vrc.Contains(13))) << fatal;
        expect(!(vrc.Contains(14))) << fatal;
        expect(vrc.Contains(15)) << fatal;
        expect(!(vrc.Contains(16))) << fatal;
        expect(!(vrc.Contains(std::numeric_limits<std::int64_t>::max() - 2))) << fatal;
        expect(vrc.Contains(std::numeric_limits<std::int64_t>::max() - 1)) << fatal;
        expect(!(vrc.Contains(std::numeric_limits<std::int64_t>::max()))) << fatal;

        vrc.Remove(VersionRange(-5, -3));

        expect(!(vrc.Contains(-6))) << fatal;
        expect(!(vrc.Contains(-5))) << fatal;
        expect(!(vrc.Contains(-4))) << fatal;
        expect(vrc.Contains(-3)) << fatal;
        expect(vrc.Contains(-2)) << fatal;
        expect(!(vrc.Contains(-1))) << fatal;
        expect(vrc.Contains(0)) << fatal;
        expect(vrc.Contains(1)) << fatal;
        expect(vrc.Contains(2)) << fatal;
        expect(!(vrc.Contains(3))) << fatal;
        expect(!(vrc.Contains(4))) << fatal;
        expect(!(vrc.Contains(5))) << fatal;
        expect(vrc.Contains(6)) << fatal;
        expect(vrc.Contains(7)) << fatal;
        expect(vrc.Contains(8)) << fatal;
        expect(vrc.Contains(9)) << fatal;
        expect(vrc.Contains(10)) << fatal;
        expect(vrc.Contains(11)) << fatal;
        expect(!(vrc.Contains(12))) << fatal;
        expect(!(vrc.Contains(13))) << fatal;
        expect(!(vrc.Contains(14))) << fatal;
        expect(vrc.Contains(15)) << fatal;
        expect(!(vrc.Contains(16))) << fatal;
        expect(!(vrc.Contains(std::numeric_limits<std::int64_t>::max() - 2))) << fatal;
        expect(vrc.Contains(std::numeric_limits<std::int64_t>::max() - 1)) << fatal;
        expect(!(vrc.Contains(std::numeric_limits<std::int64_t>::max()))) << fatal;

        vrc.Remove(VersionRange(-10, 20));

        expect(!(vrc.Contains(-6))) << fatal;
        expect(!(vrc.Contains(-5))) << fatal;
        expect(!(vrc.Contains(-4))) << fatal;
        expect(!(vrc.Contains(-3))) << fatal;
        expect(!(vrc.Contains(-2))) << fatal;
        expect(!(vrc.Contains(-1))) << fatal;
        expect(!(vrc.Contains(0))) << fatal;
        expect(!(vrc.Contains(1))) << fatal;
        expect(!(vrc.Contains(2))) << fatal;
        expect(!(vrc.Contains(3))) << fatal;
        expect(!(vrc.Contains(4))) << fatal;
        expect(!(vrc.Contains(5))) << fatal;
        expect(!(vrc.Contains(6))) << fatal;
        expect(!(vrc.Contains(7))) << fatal;
        expect(!(vrc.Contains(8))) << fatal;
        expect(!(vrc.Contains(9))) << fatal;
        expect(!(vrc.Contains(10))) << fatal;
        expect(!(vrc.Contains(11))) << fatal;
        expect(!(vrc.Contains(12))) << fatal;
        expect(!(vrc.Contains(13))) << fatal;
        expect(!(vrc.Contains(14))) << fatal;
        expect(!(vrc.Contains(15))) << fatal;
        expect(!(vrc.Contains(16))) << fatal;
        expect(!(vrc.Contains(std::numeric_limits<std::int64_t>::max() - 2))) << fatal;
        expect(vrc.Contains(std::numeric_limits<std::int64_t>::max() - 1)) << fatal;
        expect(!(vrc.Contains(std::numeric_limits<std::int64_t>::max()))) << fatal;

        vrc.Remove(VersionRange(std::numeric_limits<std::int64_t>::max()-1, std::numeric_limits<std::int64_t>::max()));

        expect(!(vrc.Contains(-6))) << fatal;
        expect(!(vrc.Contains(-5))) << fatal;
        expect(!(vrc.Contains(-4))) << fatal;
        expect(!(vrc.Contains(-3))) << fatal;
        expect(!(vrc.Contains(-2))) << fatal;
        expect(!(vrc.Contains(-1))) << fatal;
        expect(!(vrc.Contains(0))) << fatal;
        expect(!(vrc.Contains(1))) << fatal;
        expect(!(vrc.Contains(2))) << fatal;
        expect(!(vrc.Contains(3))) << fatal;
        expect(!(vrc.Contains(4))) << fatal;
        expect(!(vrc.Contains(5))) << fatal;
        expect(!(vrc.Contains(6))) << fatal;
        expect(!(vrc.Contains(7))) << fatal;
        expect(!(vrc.Contains(8))) << fatal;
        expect(!(vrc.Contains(9))) << fatal;
        expect(!(vrc.Contains(10))) << fatal;
        expect(!(vrc.Contains(11))) << fatal;
        expect(!(vrc.Contains(12))) << fatal;
        expect(!(vrc.Contains(13))) << fatal;
        expect(!(vrc.Contains(14))) << fatal;
        expect(!(vrc.Contains(15))) << fatal;
        expect(!(vrc.Contains(16))) << fatal;
        expect(!(vrc.Contains(std::numeric_limits<std::int64_t>::max() - 2))) << fatal;
        expect(!(vrc.Contains(std::numeric_limits<std::int64_t>::max() - 1))) << fatal;
        expect(!(vrc.Contains(std::numeric_limits<std::int64_t>::max()))) << fatal;
    }

    void Cases::TestRemoveExact()
    {
        {
            VersionRangeCollection vrc;

            vrc.Remove(-1);
            expect(0 == vrc.VersionRanges.size()) << fatal;

            vrc.Remove(0);
            expect(0 == vrc.VersionRanges.size()) << fatal;

            vrc.Remove(1);
            expect(0 == vrc.VersionRanges.size()) << fatal;
        }

        {
            VersionRangeCollection vrcOrig(0, 1);
            VersionRangeCollection vrc = vrcOrig;

            vrc.Remove(-1);
            expect(1u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(1 == vrc.VersionRanges[0].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(0);
            expect(0 == vrc.VersionRanges.size()) << fatal;

            vrc = vrcOrig;

            vrc.Remove(1);
            expect(1u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(1 == vrc.VersionRanges[0].EndVersion, vrc);
        }

        {
            VersionRangeCollection vrcOrig(0, 2);
            VersionRangeCollection vrc = vrcOrig;

            vrc.Remove(-1);
            expect(1u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[0].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(0);
            expect(1u == vrc.VersionRanges.size()) << fatal;
            VERIFY(1 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[0].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(1);
            expect(1u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(1 == vrc.VersionRanges[0].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(2);
            expect(1u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[0].EndVersion, vrc);
        }

        {
            VersionRangeCollection vrcOrig(0, 3);
            VersionRangeCollection vrc = vrcOrig;

            vrc.Remove(-1);
            expect(1u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[0].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(0);
            expect(1u == vrc.VersionRanges.size()) << fatal;
            VERIFY(1 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[0].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(1);
            expect(2u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(1 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[1].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(2);
            expect(1u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[0].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(3);
            expect(1u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[0].EndVersion, vrc);
        }

        {
            VersionRangeCollection vrcOrig(0, 1);
            vrcOrig.Add(VersionRange(2, 3));
            vrcOrig.Add(VersionRange(4, 5));
            VersionRangeCollection vrc = vrcOrig;

            vrc.Remove(-1);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(1 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(5 == vrc.VersionRanges[2].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(0);
            expect(2u == vrc.VersionRanges.size()) << fatal;
            VERIFY(2 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(5 == vrc.VersionRanges[1].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(1);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(1 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(5 == vrc.VersionRanges[2].EndVersion, vrc);
        }

        {
            VersionRangeCollection vrcOrig(0, 1);
            vrcOrig.Add(VersionRange(2, 3));
            vrcOrig.Add(VersionRange(4, 5));
            VersionRangeCollection vrc = vrcOrig;

            vrc.Remove(1);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(1 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(5 == vrc.VersionRanges[2].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(2);
            expect(2u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(1 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(5 == vrc.VersionRanges[1].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(3);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(1 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(5 == vrc.VersionRanges[2].EndVersion, vrc);
        }

        {
            VersionRangeCollection vrcOrig(0, 1);
            vrcOrig.Add(VersionRange(2, 3));
            vrcOrig.Add(VersionRange(4, 5));
            VersionRangeCollection vrc = vrcOrig;

            vrc.Remove(3);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(1 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(5 == vrc.VersionRanges[2].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(4);
            expect(2u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(1 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[1].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(5);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(1 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(5 == vrc.VersionRanges[2].EndVersion, vrc);
        }

        {
            VersionRangeCollection vrcOrig(0, 2);
            vrcOrig.Add(VersionRange(3, 5));
            vrcOrig.Add(VersionRange(6, 8));
            VersionRangeCollection vrc = vrcOrig;

            vrc.Remove(0);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(1 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(5 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(6 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(8 == vrc.VersionRanges[2].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(1);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(1 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(5 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(6 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(8 == vrc.VersionRanges[2].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(2);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(5 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(6 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(8 == vrc.VersionRanges[2].EndVersion, vrc);
        }

        {
            VersionRangeCollection vrcOrig(0, 2);
            vrcOrig.Add(VersionRange(3, 5));
            vrcOrig.Add(VersionRange(6, 8));
            VersionRangeCollection vrc = vrcOrig;

            vrc.Remove(3);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(5 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(6 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(8 == vrc.VersionRanges[2].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(4);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(6 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(8 == vrc.VersionRanges[2].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(5);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(5 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(6 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(8 == vrc.VersionRanges[2].EndVersion, vrc);
        }

        {
            VersionRangeCollection vrcOrig(0, 2);
            vrcOrig.Add(VersionRange(3, 5));
            vrcOrig.Add(VersionRange(6, 8));
            VersionRangeCollection vrc = vrcOrig;

            vrc.Remove(6);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(5 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(7 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(8 == vrc.VersionRanges[2].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(7);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(5 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(6 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(7 == vrc.VersionRanges[2].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(8);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(5 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(6 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(8 == vrc.VersionRanges[2].EndVersion, vrc);
        }

        {
            VersionRangeCollection vrcOrig(0, 3);
            vrcOrig.Add(VersionRange(4, 7));
            vrcOrig.Add(VersionRange(8, 11));
            VersionRangeCollection vrc = vrcOrig;

            vrc.Remove(0);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(1 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(7 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(8 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(11 == vrc.VersionRanges[2].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(1);
            expect(4u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(1 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(7 == vrc.VersionRanges[2].EndVersion, vrc);
            VERIFY(8 == vrc.VersionRanges[3].StartVersion, vrc);
            VERIFY(11 == vrc.VersionRanges[3].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(2);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(2 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(7 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(8 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(11 == vrc.VersionRanges[2].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(3);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(7 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(8 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(11 == vrc.VersionRanges[2].EndVersion, vrc);
        }

        {
            VersionRangeCollection vrcOrig(0, 3);
            vrcOrig.Add(VersionRange(4, 7));
            vrcOrig.Add(VersionRange(8, 11));
            VersionRangeCollection vrc = vrcOrig;

            vrc.Remove(4);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(5 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(7 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(8 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(11 == vrc.VersionRanges[2].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(5);
            expect(4u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(5 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(6 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(7 == vrc.VersionRanges[2].EndVersion, vrc);
            VERIFY(8 == vrc.VersionRanges[3].StartVersion, vrc);
            VERIFY(11 == vrc.VersionRanges[3].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(6);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(6 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(8 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(11 == vrc.VersionRanges[2].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(7);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(7 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(8 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(11 == vrc.VersionRanges[2].EndVersion, vrc);
        }

        {
            VersionRangeCollection vrcOrig(0, 3);
            vrcOrig.Add(VersionRange(4, 7));
            vrcOrig.Add(VersionRange(8, 11));
            VersionRangeCollection vrc = vrcOrig;

            vrc.Remove(8);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(7 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(9 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(11 == vrc.VersionRanges[2].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(9);
            expect(4u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(7 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(8 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(9 == vrc.VersionRanges[2].EndVersion, vrc);
            VERIFY(10 == vrc.VersionRanges[3].StartVersion, vrc);
            VERIFY(11 == vrc.VersionRanges[3].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(10);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(7 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(8 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(10 == vrc.VersionRanges[2].EndVersion, vrc);

            vrc = vrcOrig;

            vrc.Remove(11);
            expect(3u == vrc.VersionRanges.size()) << fatal;
            VERIFY(0 == vrc.VersionRanges[0].StartVersion, vrc);
            VERIFY(3 == vrc.VersionRanges[0].EndVersion, vrc);
            VERIFY(4 == vrc.VersionRanges[1].StartVersion, vrc);
            VERIFY(7 == vrc.VersionRanges[1].EndVersion, vrc);
            VERIFY(8 == vrc.VersionRanges[2].StartVersion, vrc);
            VERIFY(11 == vrc.VersionRanges[2].EndVersion, vrc);
        }
    }

    // Test basic functionality of Merge()
    //
    void Cases::TestMerge()
    {
        VersionRangeCollection vrc1;

        // merge with empty collection
        vrc1.Merge(VersionRangeCollection(3, 6));
        VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(3 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(6 == vrc1.VersionRanges[0].EndVersion, vrc1)

        // range is subset of existing
        vrc1.Merge(VersionRangeCollection(3, 4));
        VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(3 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(6 == vrc1.VersionRanges[0].EndVersion, vrc1)

        vrc1.Merge(VersionRangeCollection(4, 6));
        VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(3 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(6 == vrc1.VersionRanges[0].EndVersion, vrc1)

        vrc1.Merge(VersionRangeCollection(4, 5));
        VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(3 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(6 == vrc1.VersionRanges[0].EndVersion, vrc1)

        vrc1.Merge(VersionRangeCollection(3, 6));
        VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(3 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(6 == vrc1.VersionRanges[0].EndVersion, vrc1)

        // range extends start version only
        vrc1.Merge(VersionRangeCollection(2, 4));
        VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(2 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(6 == vrc1.VersionRanges[0].EndVersion, vrc1)

        // range extends end version only
        vrc1.Merge(VersionRangeCollection(4, 7));
        VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(2 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(7 == vrc1.VersionRanges[0].EndVersion, vrc1)
        
        // range extends both start and end versions
        vrc1.Merge(VersionRangeCollection(1, 8));
        VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(8 == vrc1.VersionRanges[0].EndVersion, vrc1)

        // range adds a hole exactly at end
        vrc1.Merge(VersionRangeCollection(9, 15));
        VERIFY(2u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(8 == vrc1.VersionRanges[0].EndVersion, vrc1)
        VERIFY(9 == vrc1.VersionRanges[1].StartVersion, vrc1)
        VERIFY(15 == vrc1.VersionRanges[1].EndVersion, vrc1)

        // range merges hole exactly
        vrc1.Merge(VersionRangeCollection(8, 9));
        VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(15 == vrc1.VersionRanges[0].EndVersion, vrc1)

        // range adds a hole past end
        vrc1.Merge(VersionRangeCollection(17, 20));
        VERIFY(2u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(15 == vrc1.VersionRanges[0].EndVersion, vrc1)
        VERIFY(17 == vrc1.VersionRanges[1].StartVersion, vrc1)
        VERIFY(20 == vrc1.VersionRanges[1].EndVersion, vrc1)
        
        // range merges hole overlapping start version
        vrc1.Merge(VersionRangeCollection(14, 17));
        VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(20 == vrc1.VersionRanges[0].EndVersion, vrc1)

        // range adds a hole past end
        vrc1.Merge(VersionRangeCollection(25, 30));
        VERIFY(2u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(20 == vrc1.VersionRanges[0].EndVersion, vrc1)
        VERIFY(25 == vrc1.VersionRanges[1].StartVersion, vrc1)
        VERIFY(30 == vrc1.VersionRanges[1].EndVersion, vrc1)
        
        // range merges hole overlapping end version
        vrc1.Merge(VersionRangeCollection(20, 26));
        VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(30 == vrc1.VersionRanges[0].EndVersion, vrc1)

        // add two holes
        vrc1.Merge(VersionRangeCollection(31, 32));
        vrc1.Merge(VersionRangeCollection(33, 34));
        VERIFY(3u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(30 == vrc1.VersionRanges[0].EndVersion, vrc1)
        VERIFY(31 == vrc1.VersionRanges[1].StartVersion, vrc1)
        VERIFY(32 == vrc1.VersionRanges[1].EndVersion, vrc1)
        VERIFY(33 == vrc1.VersionRanges[2].StartVersion, vrc1)
        VERIFY(34 == vrc1.VersionRanges[2].EndVersion, vrc1)
        
        // range merges across two holes
        vrc1.Merge(VersionRangeCollection(30, 33));
        VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(34 == vrc1.VersionRanges[0].EndVersion, vrc1)

        // add two holes at once
        VersionRangeCollection vrc2(35,36);
        vrc2.Merge(VersionRangeCollection(37, 38));
        vrc1.Merge(vrc2);
        VERIFY(3u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(34 == vrc1.VersionRanges[0].EndVersion, vrc1)
        VERIFY(35 == vrc1.VersionRanges[1].StartVersion, vrc1)
        VERIFY(36 == vrc1.VersionRanges[1].EndVersion, vrc1)
        VERIFY(37 == vrc1.VersionRanges[2].StartVersion, vrc1)
        VERIFY(38 == vrc1.VersionRanges[2].EndVersion, vrc1)

        // add two more holes and merge both collections (don't clear vrc2)
        vrc2.Merge(VersionRangeCollection(39, 40));
        vrc2.Merge(VersionRangeCollection(41, 42));
        vrc1.Merge(vrc2);
        VERIFY(5u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(34 == vrc1.VersionRanges[0].EndVersion, vrc1)
        VERIFY(35 == vrc1.VersionRanges[1].StartVersion, vrc1)
        VERIFY(36 == vrc1.VersionRanges[1].EndVersion, vrc1)
        VERIFY(37 == vrc1.VersionRanges[2].StartVersion, vrc1)
        VERIFY(38 == vrc1.VersionRanges[2].EndVersion, vrc1)
        VERIFY(39 == vrc1.VersionRanges[3].StartVersion, vrc1)
        VERIFY(40 == vrc1.VersionRanges[3].EndVersion, vrc1)
        VERIFY(41 == vrc1.VersionRanges[4].StartVersion, vrc1)
        VERIFY(42 == vrc1.VersionRanges[4].EndVersion, vrc1)

        // fill in all holes
        vrc2.Clear();
        vrc2.Merge(VersionRangeCollection(34, 35));
        vrc2.Merge(VersionRangeCollection(36, 37));
        vrc2.Merge(VersionRangeCollection(38, 39));
        vrc2.Merge(VersionRangeCollection(40, 41));
        vrc1.Merge(vrc2);
        VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(42 == vrc1.VersionRanges[0].EndVersion, vrc1)

        // input only needs to be in sorted non-decreasing start version order
        vrc2.Clear();
        vrc2.Merge(VersionRangeCollection(1, 5));
        vrc2.Merge(VersionRangeCollection(1, 4));
        vrc2.Merge(VersionRangeCollection(1, 3));
        vrc2.Merge(VersionRangeCollection(2, 3));
        vrc2.Merge(VersionRangeCollection(3, 4));
        vrc2.Merge(VersionRangeCollection(3, 7));
        vrc2.Merge(VersionRangeCollection(3, 5));
        vrc2.Merge(VersionRangeCollection(3, 4));
        vrc2.Merge(VersionRangeCollection(10, 15));
        vrc2.Merge(VersionRangeCollection(10, 14));
        vrc2.Merge(VersionRangeCollection(10, 13));
        vrc2.Merge(VersionRangeCollection(40, 42));
        vrc2.Merge(VersionRangeCollection(40, 41));
        vrc1.Merge(vrc2);
        VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(42 == vrc1.VersionRanges[0].EndVersion, vrc1)

        // add two holes at once
        vrc2.Clear();
        vrc2.Merge(VersionRangeCollection(43, 45));
        vrc2.Merge(VersionRangeCollection(46, 48));
        vrc1.Merge(vrc2);
        VERIFY(3u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(42 == vrc1.VersionRanges[0].EndVersion, vrc1)
        VERIFY(43 == vrc1.VersionRanges[1].StartVersion, vrc1)
        VERIFY(45 == vrc1.VersionRanges[1].EndVersion, vrc1)
        VERIFY(46 == vrc1.VersionRanges[2].StartVersion, vrc1)
        VERIFY(48 == vrc1.VersionRanges[2].EndVersion, vrc1)

        // test special-case optimization of merging to end: equal to start version
        vrc1.Merge(VersionRangeCollection(46, 49));
        VERIFY(3u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(42 == vrc1.VersionRanges[0].EndVersion, vrc1)
        VERIFY(43 == vrc1.VersionRanges[1].StartVersion, vrc1)
        VERIFY(45 == vrc1.VersionRanges[1].EndVersion, vrc1)
        VERIFY(46 == vrc1.VersionRanges[2].StartVersion, vrc1)
        VERIFY(49 == vrc1.VersionRanges[2].EndVersion, vrc1)
        
        // test special-case optimization of merging to end: greater than start version
        vrc1.Merge(VersionRangeCollection(48, 50));
        VERIFY(3u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(42 == vrc1.VersionRanges[0].EndVersion, vrc1)
        VERIFY(43 == vrc1.VersionRanges[1].StartVersion, vrc1)
        VERIFY(45 == vrc1.VersionRanges[1].EndVersion, vrc1)
        VERIFY(46 == vrc1.VersionRanges[2].StartVersion, vrc1)
        VERIFY(50 == vrc1.VersionRanges[2].EndVersion, vrc1)
        
        // test special-case optimization of merging to end: equal to end version
        vrc1.Merge(VersionRangeCollection(50, 51));
        VERIFY(3u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(42 == vrc1.VersionRanges[0].EndVersion, vrc1)
        VERIFY(43 == vrc1.VersionRanges[1].StartVersion, vrc1)
        VERIFY(45 == vrc1.VersionRanges[1].EndVersion, vrc1)
        VERIFY(46 == vrc1.VersionRanges[2].StartVersion, vrc1)
        VERIFY(51 == vrc1.VersionRanges[2].EndVersion, vrc1)
        
        // test special-case optimization of merging to end: greater than end version
        vrc1.Merge(VersionRangeCollection(52, 53));
        VERIFY(4u == vrc1.VersionRanges.size(), vrc1)
        VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
        VERIFY(42 == vrc1.VersionRanges[0].EndVersion, vrc1)
        VERIFY(43 == vrc1.VersionRanges[1].StartVersion, vrc1)
        VERIFY(45 == vrc1.VersionRanges[1].EndVersion, vrc1)
        VERIFY(46 == vrc1.VersionRanges[2].StartVersion, vrc1)
        VERIFY(51 == vrc1.VersionRanges[2].EndVersion, vrc1)
        VERIFY(52 == vrc1.VersionRanges[3].StartVersion, vrc1)
        VERIFY(53 == vrc1.VersionRanges[3].EndVersion, vrc1)
    }

    void Cases::TestSplit()
    {
        // test empty range collections
        {
            VersionRangeCollection vrc1;
            VersionRangeCollection vrc2;

            vrc1.Split(-1, vrc2);

            VERIFY(0u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(0u == vrc2.VersionRanges.size(), vrc2)
        }

        {
            VersionRangeCollection vrc1;
            VersionRangeCollection vrc2;

            vrc1.Split(0, vrc2);

            VERIFY(0u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(0u == vrc2.VersionRanges.size(), vrc2)
        }

        {
            VersionRangeCollection vrc1;
            VersionRangeCollection vrc2;

            vrc1.Split(1, vrc2);

            VERIFY(0u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(0u == vrc2.VersionRanges.size(), vrc2)
        }

        // test single range of size 1 (start and end only)
        {
            VersionRangeCollection vrc1(0, 1);
            VersionRangeCollection vrc2;

            vrc1.Split(-1, vrc2);

            VERIFY(0u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(1u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(1 == vrc2.VersionRanges[0].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 1);
            VersionRangeCollection vrc2;

            vrc1.Split(0, vrc2);

            VERIFY(0u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(1u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(1 == vrc2.VersionRanges[0].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 1);
            VersionRangeCollection vrc2;

            vrc1.Split(1, vrc2);

            VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(0u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(1 == vrc1.VersionRanges[0].EndVersion, vrc1)
        }

        {
            VersionRangeCollection vrc1(0, 1);
            VersionRangeCollection vrc2;

            vrc1.Split(2, vrc2);

            VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(0u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(1 == vrc1.VersionRanges[0].EndVersion, vrc1)
        }

        // test single range of size > 1 (start, middle, and end)
        {
            VersionRangeCollection vrc1(0, 2);
            VersionRangeCollection vrc2;

            vrc1.Split(-1, vrc2);

            VERIFY(0u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(1u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(2 == vrc2.VersionRanges[0].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            VersionRangeCollection vrc2;

            vrc1.Split(0, vrc2);

            VERIFY(0u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(1u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(2 == vrc2.VersionRanges[0].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            VersionRangeCollection vrc2;

            vrc1.Split(1, vrc2);

            VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(1u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(1 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(1 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(2 == vrc2.VersionRanges[0].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            VersionRangeCollection vrc2;

            vrc1.Split(2, vrc2);

            VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(0u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(2 == vrc1.VersionRanges[0].EndVersion, vrc1)
        }

        // test two ranges each of size 1
        {
            VersionRangeCollection vrc1(0, 1);
            vrc1.Add(VersionRange(2, 3));
            VersionRangeCollection vrc2;

            vrc1.Split(-1, vrc2);

            VERIFY(0u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(2u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(1 == vrc2.VersionRanges[0].EndVersion, vrc2)
            VERIFY(2 == vrc2.VersionRanges[1].StartVersion, vrc2)
            VERIFY(3 == vrc2.VersionRanges[1].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 1);
            vrc1.Add(VersionRange(2, 3));
            VersionRangeCollection vrc2;

            vrc1.Split(0, vrc2);

            VERIFY(0u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(2u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(1 == vrc2.VersionRanges[0].EndVersion, vrc2)
            VERIFY(2 == vrc2.VersionRanges[1].StartVersion, vrc2)
            VERIFY(3 == vrc2.VersionRanges[1].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 1);
            vrc1.Add(VersionRange(2, 3));
            VersionRangeCollection vrc2;

            vrc1.Split(1, vrc2);

            VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(1u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(1 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(2 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(3 == vrc2.VersionRanges[0].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 1);
            vrc1.Add(VersionRange(2, 3));
            VersionRangeCollection vrc2;

            vrc1.Split(2, vrc2);

            VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(1u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(1 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(2 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(3 == vrc2.VersionRanges[0].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 1);
            vrc1.Add(VersionRange(2, 3));
            VersionRangeCollection vrc2;

            vrc1.Split(3, vrc2);

            VERIFY(2u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(0u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(1 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(2 == vrc1.VersionRanges[1].StartVersion, vrc1)
            VERIFY(3 == vrc1.VersionRanges[1].EndVersion, vrc1)
        }

        {
            VersionRangeCollection vrc1(0, 1);
            vrc1.Add(VersionRange(2, 3));
            VersionRangeCollection vrc2;

            vrc1.Split(4, vrc2);

            VERIFY(2u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(0u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(1 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(2 == vrc1.VersionRanges[1].StartVersion, vrc1)
            VERIFY(3 == vrc1.VersionRanges[1].EndVersion, vrc1)
        }

        // test two ranges each of size > 1
        {
            VersionRangeCollection vrc1(0, 2);
            vrc1.Add(VersionRange(3, 5));
            VersionRangeCollection vrc2;

            vrc1.Split(-1, vrc2);

            VERIFY(0u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(2u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(2 == vrc2.VersionRanges[0].EndVersion, vrc2)
            VERIFY(3 == vrc2.VersionRanges[1].StartVersion, vrc2)
            VERIFY(5 == vrc2.VersionRanges[1].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            vrc1.Add(VersionRange(3, 5));
            VersionRangeCollection vrc2;

            vrc1.Split(0, vrc2);

            VERIFY(0u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(2u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(2 == vrc2.VersionRanges[0].EndVersion, vrc2)
            VERIFY(3 == vrc2.VersionRanges[1].StartVersion, vrc2)
            VERIFY(5 == vrc2.VersionRanges[1].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            vrc1.Add(VersionRange(3, 5));
            VersionRangeCollection vrc2;

            vrc1.Split(1, vrc2);

            VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(2u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(1 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(1 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(2 == vrc2.VersionRanges[0].EndVersion, vrc2)
            VERIFY(3 == vrc2.VersionRanges[1].StartVersion, vrc2)
            VERIFY(5 == vrc2.VersionRanges[1].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            vrc1.Add(VersionRange(3, 5));
            VersionRangeCollection vrc2;

            vrc1.Split(2, vrc2);

            VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(1u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(2 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(3 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(5 == vrc2.VersionRanges[0].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            vrc1.Add(VersionRange(3, 5));
            VersionRangeCollection vrc2;

            vrc1.Split(3, vrc2);

            VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(1u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(2 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(3 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(5 == vrc2.VersionRanges[0].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            vrc1.Add(VersionRange(3, 5));
            VersionRangeCollection vrc2;

            vrc1.Split(4, vrc2);

            VERIFY(2u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(1u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(2 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(3 == vrc1.VersionRanges[1].StartVersion, vrc1)
            VERIFY(4 == vrc1.VersionRanges[1].EndVersion, vrc1)
            VERIFY(4 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(5 == vrc2.VersionRanges[0].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            vrc1.Add(VersionRange(3, 5));
            VersionRangeCollection vrc2;

            vrc1.Split(5, vrc2);

            VERIFY(2u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(0u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(2 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(3 == vrc1.VersionRanges[1].StartVersion, vrc1)
            VERIFY(5 == vrc1.VersionRanges[1].EndVersion, vrc1)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            vrc1.Add(VersionRange(3, 5));
            VersionRangeCollection vrc2;

            vrc1.Split(6, vrc2);

            VERIFY(2u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(0u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(2 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(3 == vrc1.VersionRanges[1].StartVersion, vrc1)
            VERIFY(5 == vrc1.VersionRanges[1].EndVersion, vrc1)
        }

        // test three ranges (middle range exists)
        {
            VersionRangeCollection vrc1(0, 2);
            vrc1.Add(VersionRange(3, 5));
            vrc1.Add(VersionRange(6, 8));
            VersionRangeCollection vrc2;

            vrc1.Split(-1, vrc2);

            VERIFY(0u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(3u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(2 == vrc2.VersionRanges[0].EndVersion, vrc2)
            VERIFY(3 == vrc2.VersionRanges[1].StartVersion, vrc2)
            VERIFY(5 == vrc2.VersionRanges[1].EndVersion, vrc2)
            VERIFY(6 == vrc2.VersionRanges[2].StartVersion, vrc2)
            VERIFY(8 == vrc2.VersionRanges[2].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            vrc1.Add(VersionRange(3, 5));
            vrc1.Add(VersionRange(6, 8));
            VersionRangeCollection vrc2;

            vrc1.Split(0, vrc2);

            VERIFY(0u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(3u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(2 == vrc2.VersionRanges[0].EndVersion, vrc2)
            VERIFY(3 == vrc2.VersionRanges[1].StartVersion, vrc2)
            VERIFY(5 == vrc2.VersionRanges[1].EndVersion, vrc2)
            VERIFY(6 == vrc2.VersionRanges[2].StartVersion, vrc2)
            VERIFY(8 == vrc2.VersionRanges[2].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            vrc1.Add(VersionRange(3, 5));
            vrc1.Add(VersionRange(6, 8));
            VersionRangeCollection vrc2;

            vrc1.Split(1, vrc2);

            VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(3u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(1 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(1 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(2 == vrc2.VersionRanges[0].EndVersion, vrc2)
            VERIFY(3 == vrc2.VersionRanges[1].StartVersion, vrc2)
            VERIFY(5 == vrc2.VersionRanges[1].EndVersion, vrc2)
            VERIFY(6 == vrc2.VersionRanges[2].StartVersion, vrc2)
            VERIFY(8 == vrc2.VersionRanges[2].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            vrc1.Add(VersionRange(3, 5));
            vrc1.Add(VersionRange(6, 8));
            VersionRangeCollection vrc2;

            vrc1.Split(2, vrc2);

            VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(2u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(2 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(3 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(5 == vrc2.VersionRanges[0].EndVersion, vrc2)
            VERIFY(6 == vrc2.VersionRanges[1].StartVersion, vrc2)
            VERIFY(8 == vrc2.VersionRanges[1].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            vrc1.Add(VersionRange(3, 5));
            vrc1.Add(VersionRange(6, 8));
            VersionRangeCollection vrc2;

            vrc1.Split(3, vrc2);

            VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(2u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(2 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(3 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(5 == vrc2.VersionRanges[0].EndVersion, vrc2)
            VERIFY(6 == vrc2.VersionRanges[1].StartVersion, vrc2)
            VERIFY(8 == vrc2.VersionRanges[1].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            vrc1.Add(VersionRange(3, 5));
            vrc1.Add(VersionRange(6, 8));
            VersionRangeCollection vrc2;

            vrc1.Split(4, vrc2);

            VERIFY(2u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(2u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(2 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(3 == vrc1.VersionRanges[1].StartVersion, vrc1)
            VERIFY(4 == vrc1.VersionRanges[1].EndVersion, vrc1)
            VERIFY(4 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(5 == vrc2.VersionRanges[0].EndVersion, vrc2)
            VERIFY(6 == vrc2.VersionRanges[1].StartVersion, vrc2)
            VERIFY(8 == vrc2.VersionRanges[1].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            vrc1.Add(VersionRange(3, 5));
            vrc1.Add(VersionRange(6, 8));
            VersionRangeCollection vrc2;

            vrc1.Split(5, vrc2);

            VERIFY(2u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(1u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(2 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(3 == vrc1.VersionRanges[1].StartVersion, vrc1)
            VERIFY(5 == vrc1.VersionRanges[1].EndVersion, vrc1)
            VERIFY(6 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(8 == vrc2.VersionRanges[0].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            vrc1.Add(VersionRange(3, 5));
            vrc1.Add(VersionRange(6, 8));
            VersionRangeCollection vrc2;

            vrc1.Split(6, vrc2);

            VERIFY(2u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(1u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(2 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(3 == vrc1.VersionRanges[1].StartVersion, vrc1)
            VERIFY(5 == vrc1.VersionRanges[1].EndVersion, vrc1)
            VERIFY(6 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(8 == vrc2.VersionRanges[0].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            vrc1.Add(VersionRange(3, 5));
            vrc1.Add(VersionRange(6, 8));
            VersionRangeCollection vrc2;

            vrc1.Split(7, vrc2);

            VERIFY(3u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(1u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(2 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(3 == vrc1.VersionRanges[1].StartVersion, vrc1)
            VERIFY(5 == vrc1.VersionRanges[1].EndVersion, vrc1)
            VERIFY(6 == vrc1.VersionRanges[2].StartVersion, vrc1)
            VERIFY(7 == vrc1.VersionRanges[2].EndVersion, vrc1)
            VERIFY(7 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(8 == vrc2.VersionRanges[0].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            vrc1.Add(VersionRange(3, 5));
            vrc1.Add(VersionRange(6, 8));
            VersionRangeCollection vrc2;

            vrc1.Split(8, vrc2);

            VERIFY(3u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(0u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(2 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(3 == vrc1.VersionRanges[1].StartVersion, vrc1)
            VERIFY(5 == vrc1.VersionRanges[1].EndVersion, vrc1)
            VERIFY(6 == vrc1.VersionRanges[2].StartVersion, vrc1)
            VERIFY(8 == vrc1.VersionRanges[2].EndVersion, vrc1)
        }

        {
            VersionRangeCollection vrc1(0, 2);
            vrc1.Add(VersionRange(3, 5));
            vrc1.Add(VersionRange(6, 8));
            VersionRangeCollection vrc2;

            vrc1.Split(9, vrc2);

            VERIFY(3u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(0u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(0 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(2 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(3 == vrc1.VersionRanges[1].StartVersion, vrc1)
            VERIFY(5 == vrc1.VersionRanges[1].EndVersion, vrc1)
            VERIFY(6 == vrc1.VersionRanges[2].StartVersion, vrc1)
            VERIFY(8 == vrc1.VersionRanges[2].EndVersion, vrc1)
        }

        // test hole size > 1
        {
            VersionRangeCollection vrc1(1, 3);
            vrc1.Add(VersionRange(7, 9));
            VersionRangeCollection vrc2;

            vrc1.Split(4, vrc2);

            VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(1u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(3 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(7 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(9 == vrc2.VersionRanges[0].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(1, 3);
            vrc1.Add(VersionRange(7, 9));
            VersionRangeCollection vrc2;

            vrc1.Split(5, vrc2);

            VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(1u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(3 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(7 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(9 == vrc2.VersionRanges[0].EndVersion, vrc2)
        }

        {
            VersionRangeCollection vrc1(1, 3);
            vrc1.Add(VersionRange(7, 9));
            VersionRangeCollection vrc2;

            vrc1.Split(6, vrc2);

            VERIFY(1u == vrc1.VersionRanges.size(), vrc1)
            VERIFY(1u == vrc2.VersionRanges.size(), vrc2)
            VERIFY(1 == vrc1.VersionRanges[0].StartVersion, vrc1)
            VERIFY(3 == vrc1.VersionRanges[0].EndVersion, vrc1)
            VERIFY(7 == vrc2.VersionRanges[0].StartVersion, vrc2)
            VERIFY(9 == vrc2.VersionRanges[0].EndVersion, vrc2)
        }
    }

    void Cases::TestSplitRandom()
    {
        Random rand(static_cast<int>(DateTime::Now().Ticks));

        int iterations = 50;
        for (auto ix=0; ix<iterations; ++ix)
        {
            VersionRangeCollection vrc1;
            VersionRangeCollection vrc2;

            int maxRangeSize = 10;
            int maxRangeCount = 10;
            std::int64_t baseValue = 0;

            int rangeCount = rand.Next(0, maxRangeCount);
            for (auto jx=0; jx<rangeCount; ++jx)
            {
                auto start = baseValue + rand.Next(0, maxRangeSize);
                auto end = start + rand.Next(1, maxRangeSize);
                baseValue = end;

                vrc1.Add(VersionRange(start, end));
            }

            std::int64_t split = rand.Next(-2, static_cast<int>(baseValue) + 2);

            Trace.WriteInfo(TestComponent, "*** Splitting {0} at {1}", vrc1, split);

            vrc1.Split(split, vrc2);

            Trace.WriteInfo(TestComponent, "*** Result {0} / {1}", vrc1, vrc2);

            for (auto const & range : vrc1.VersionRanges)
            {
                VERIFY(split > range.StartVersion, range);
                VERIFY(split >= range.EndVersion, range);
            }

            for (auto const & range : vrc2.VersionRanges)
            {
                VERIFY(split <= range.StartVersion, range);
                VERIFY(split < range.EndVersion, range);
            }
        }
    }

    void Cases::TestMergeRandom()
    {
        Random rand(static_cast<int>(DateTime::Now().Ticks));

        int iterations = 50;
        for (auto ix=0; ix<iterations; ++ix)
        {
            this->TestMergeRandomHelper(ix, rand);
        }
    }

    // Test that the non-optimized Add() and optimized Merge()
    // produces the same results
    //

    void Cases::TestOptimizedMergePerformance()
    {
        if (!TestVersionRangeCollection::enablePerformanceTest) 
        { 
            Trace.WriteInfo(TestComponent, "*** TestOptimizedMergePerformance disabled");
            return; 
        }

        std::vector<std::size_t> counts;
        counts.push_back(200);
        counts.push_back(2000);
        counts.push_back(20000);
        counts.push_back(40000);
        counts.push_back(80000);
        counts.push_back(100000);

        for (auto ix=0; ix<counts.size(); ++ix)
        {
            this->TestMergeLargeCollectionsHelper(counts[ix]);
        }
    }

    static const boost::ut::suite<"TestVersionRangeCollectionSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestVersionRangeCollectionSuite/TestConstruction"_test = [] { Cases().TestConstruction(); };
        "TestVersionRangeCollectionSuite/TestAddAndRemove"_test = [] { Cases().TestAddAndRemove(); };
        "TestVersionRangeCollectionSuite/TestOptimizedRemove"_test = [] { Cases().TestOptimizedRemove(); };
        "TestVersionRangeCollectionSuite/TestOptimizedRemovePerformance"_test = [] { Cases().TestOptimizedRemovePerformance(); };
        "TestVersionRangeCollectionSuite/TestContains"_test = [] { Cases().TestContains(); };
        "TestVersionRangeCollectionSuite/TestRemoveExact"_test = [] { Cases().TestRemoveExact(); };
        "TestVersionRangeCollectionSuite/TestMerge"_test = [] { Cases().TestMerge(); };
        "TestVersionRangeCollectionSuite/TestSplit"_test = [] { Cases().TestSplit(); };
        "TestVersionRangeCollectionSuite/TestSplitRandom"_test = [] { Cases().TestSplitRandom(); };
        "TestVersionRangeCollectionSuite/TestMergeRandom"_test = [] { Cases().TestMergeRandom(); };
        "TestVersionRangeCollectionSuite/TestOptimizedMergePerformance"_test = [] { Cases().TestOptimizedMergePerformance(); };
    };
    }

    void TestVersionRangeCollection::TestMergeRandomHelper(int iteration, Random & rand)
    {
        VersionRangeCollection incoming;
        VersionRangeCollection vrcadd;
        VersionRangeCollection vrcmerge;

        int maxRangeSize = 10;
        int maxRangeCount = 10;

        int rangeCount1 = rand.Next(0, maxRangeCount);
        int rangeCount2 = rand.Next(0, maxRangeCount);

        for (auto ix=0; ix<rangeCount1; ++ix)
        {
            int startVersion = rand.Next(0, rangeCount1 * maxRangeSize / 2);
            int endVersion = rand.Next(startVersion + 1, startVersion + 1 + maxRangeSize );

            incoming.Add(VersionRange(startVersion, endVersion));
        }

        for (auto ix=0; ix<rangeCount2; ++ix)
        {
            int startVersion = rand.Next(0, rangeCount2 * maxRangeSize / 2);
            int endVersion = rand.Next(startVersion + 1, startVersion + 1 + maxRangeSize );

            vrcadd.Add(VersionRange(startVersion, endVersion));
            vrcmerge.Merge(VersionRangeCollection(startVersion, endVersion));
        }

        Trace.WriteInfo(TestComponent, "*** TestMergeRandom {0}: {1} into {2} & {3}", iteration, incoming, vrcadd, vrcmerge);

        vrcadd.Test_Add(incoming);
        vrcmerge.Merge(incoming);

        Trace.WriteInfo(TestComponent, "Result {0}: {1} & {2}", iteration, vrcadd, vrcmerge);

        this->VerifyMerge(vrcadd, vrcmerge);
    }

    // Tests the performance of merging large collections
    //
    void TestVersionRangeCollection::TestMergeLargeCollectionsHelper(std::size_t count)
    {
        Stopwatch stopwatch;
        VersionRangeCollection incoming;
        VersionRangeCollection vrcadd;
        VersionRangeCollection vrcmerge;

        Trace.WriteInfo(TestComponent, "*** MergeLargeCollections ({0})", count);

        for (auto ix=0; ix<count; ix+=2)
        {
            incoming.Merge(VersionRangeCollection(ix,ix+1));
        }

        stopwatch.Restart();
        vrcmerge.Merge(incoming);
        stopwatch.Stop();

        Trace.WriteInfo(TestComponent, "Merge: {0}", stopwatch.Elapsed);
        Trace.WriteInfo(TestComponent, "{0} : {1}", vrcmerge.VersionRanges.size(), vrcmerge.VersionRanges);

        stopwatch.Restart();
        vrcadd.Test_Add(incoming);
        stopwatch.Stop();

        Trace.WriteInfo(TestComponent, "Add: {0}", stopwatch.Elapsed);
        Trace.WriteInfo(TestComponent, "{0} : {1}", vrcadd.VersionRanges.size(), vrcadd.VersionRanges);

        this->VerifyMerge(vrcadd, vrcmerge);
    }

    void TestVersionRangeCollection::VerifyMerge(VersionRangeCollection const & baseline, VersionRangeCollection const & merged)
    {
        VERIFY2(baseline.VersionRanges.size() == merged.VersionRanges.size(), baseline, merged)

        for (auto ix=0; ix<baseline.VersionRanges.size(); ++ix)
        {
            VERIFY(baseline.VersionRanges[ix].StartVersion == merged.VersionRanges[ix].StartVersion, ix)
            VERIFY(baseline.VersionRanges[ix].EndVersion == merged.VersionRanges[ix].EndVersion, ix)
        }
    }
}
