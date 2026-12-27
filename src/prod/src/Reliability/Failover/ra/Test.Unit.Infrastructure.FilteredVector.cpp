// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/boost-taef.h"

import std;
import opensf.failover.ra.infrastructure;
import opensf.failover.ra.testing;

using namespace Common;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;
using namespace std;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;

struct Functor
{
    bool operator()(int element) { return (element % 2) == 0; }
};

typedef Infrastructure::FilteredVector<int, Functor> FilteredVectorType;

class TestFilteredVector
{
protected:    
    void RunAndVerify(initializer_list<int> initialE, initializer_list<int> expectedE)
    {
        vector<int> initial(initialE.begin(), initialE.end());
        vector<int> expected(expectedE.begin(), expectedE.end());

        Functor f;
        FilteredVectorType obj(initial, f);

        vector<int> actual;
        for (auto it : obj.View())
        {
            actual.push_back(it);
        }

        Verify::VectorStrict(expected, actual);
    }

    void ClearAndVerify(initializer_list<int> initialE, initializer_list<int> finalE)
    {
        vector<int> initial(initialE.begin(), initialE.end());
        vector<int> expected(finalE.begin(), finalE.end());

        Functor f;
        FilteredVectorType obj(initial, f);

        obj.Clear();

        vector<int> filtered;
        for (auto it : obj.View())
        {
            filtered.push_back(it);
        }

        Verify::IsTrue(filtered.empty(), L"cannot contain any items after clear");
        Verify::VectorStrict(expected, initial);
    }

    void VerifyIsEmpty(initializer_list<int> initialE, bool expected)
    {
        vector<int> initial(initialE.begin(), initialE.end());

        Functor f;
        FilteredVectorType obj(initial, f);

        Verify::AreEqualLogOnError(expected, obj.IsEmpty, L"IsEmpty");
    }
};

BOOST_AUTO_TEST_SUITE(Unit)

BOOST_FIXTURE_TEST_SUITE(TestFilteredVectorSuite, TestFilteredVector)

BOOST_AUTO_TEST_CASE(EmptyRange)
{
    RunAndVerify({ }, { });
}

BOOST_AUTO_TEST_CASE(SingleElementTrue)
{
    RunAndVerify({0}, {0});
}

BOOST_AUTO_TEST_CASE(SingleElementFalse)
{
    RunAndVerify({ 1 }, {});
}

BOOST_AUTO_TEST_CASE(LeadingElementTrue)
{
    RunAndVerify({ 0, 2, 4}, { 0, 2, 4});
}

BOOST_AUTO_TEST_CASE(LeadingElementFalse)
{
    RunAndVerify({ 1, 2, 4}, { 2, 4});
}

BOOST_AUTO_TEST_CASE(IntermediateElement)
{
    RunAndVerify({ 1, 2, 3, 4, 5, 7}, { 2, 4 });
}

BOOST_AUTO_TEST_CASE(ConstVector)
{
    vector<int> initial;
    initial.push_back(0); initial.push_back(1);

    vector<int> expected;
    expected.push_back(0);

    Functor f;
    const FilteredVectorType obj(initial, f);

    vector<int> actual;
    for (auto const & item : obj.View())
    {
        actual.push_back(item);
    }

    Verify::Vector(expected, actual);
}

BOOST_AUTO_TEST_CASE(ClearEmpty)
{
    ClearAndVerify({}, {});
}

BOOST_AUTO_TEST_CASE(RepeatedTraversalReflectsChangesToTheVector)
{
    vector<int> values{1, 2, 4, 5};
    FilteredVectorType filtered(values, Functor{});
    auto const & readOnly = filtered;
    static_assert(std::is_same_v<decltype(readOnly.View().front()), int const &>);

    BOOST_REQUIRE_EQUAL(readOnly.View().front(), 2);
    values.front() = 0;
    BOOST_REQUIRE_EQUAL(readOnly.View().front(), 0);
    filtered.View().front() = 8;
    BOOST_REQUIRE_EQUAL(values.front(), 8);

    values.reserve(values.capacity() + 1);
    BOOST_REQUIRE_EQUAL(readOnly.View().back(), 4);

    filtered.Clear();
    BOOST_REQUIRE(readOnly.IsEmpty);
    values.push_back(6);
    BOOST_REQUIRE_EQUAL(readOnly.View().front(), 6);
}

BOOST_AUTO_TEST_CASE(ClearWithNothingMatchingPredicate)
{
    ClearAndVerify({ 1, 3}, { 1, 3});
}

BOOST_AUTO_TEST_CASE(ClearWithEverythingMatchingPredicate)
{
    ClearAndVerify({ 0, 2}, { });
}

BOOST_AUTO_TEST_CASE(ClearWithPartialMatch)
{
    ClearAndVerify({ 1, 2, 3}, {1, 3});
}

BOOST_AUTO_TEST_CASE(IsEmptyTest)
{
    VerifyIsEmpty({}, true);
}

BOOST_AUTO_TEST_CASE(IsEmptyWithOnlyNonMatchingElements)
{
    VerifyIsEmpty({1, 3}, true);
}

BOOST_AUTO_TEST_CASE(IsEmptyWithMixOfElements)
{
    VerifyIsEmpty({ 1, 2, 0 }, false);
}

BOOST_AUTO_TEST_CASE(IsEmptyWithMatchingElemtents)
{
    VerifyIsEmpty({ 0 }, false);
}

BOOST_AUTO_TEST_SUITE_END()


BOOST_AUTO_TEST_SUITE_END()
