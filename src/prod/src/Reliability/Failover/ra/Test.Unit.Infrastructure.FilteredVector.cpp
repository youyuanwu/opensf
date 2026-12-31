// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import boost.ut;
import opensf.failover.ra.infrastructure;
import opensf.failover.ra.testing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;

struct Functor
{
    bool operator()(int element) { return (element % 2) == 0; }
};

typedef Infrastructure::FilteredVector<int, Functor> FilteredVectorType;

class TestFilteredVector
{
protected:    
    void RunAndVerify(std::initializer_list<int> initialE, std::initializer_list<int> expectedE)
    {
        std::vector<int> initial(initialE.begin(), initialE.end());
        std::vector<int> expected(expectedE.begin(), expectedE.end());

        Functor f;
        FilteredVectorType obj(initial, f);

        std::vector<int> actual;
        for (auto it : obj.View())
        {
            actual.push_back(it);
        }

        Verify::VectorStrict(expected, actual);
    }

    void ClearAndVerify(std::initializer_list<int> initialE, std::initializer_list<int> finalE)
    {
        std::vector<int> initial(initialE.begin(), initialE.end());
        std::vector<int> expected(finalE.begin(), finalE.end());

        Functor f;
        FilteredVectorType obj(initial, f);

        obj.Clear();

        std::vector<int> filtered;
        for (auto it : obj.View())
        {
            filtered.push_back(it);
        }

        Verify::IsTrue(filtered.empty(), L"cannot contain any items after clear");
        Verify::VectorStrict(expected, initial);
    }

    void VerifyIsEmpty(std::initializer_list<int> initialE, bool expected)
    {
        std::vector<int> initial(initialE.begin(), initialE.end());

        Functor f;
        FilteredVectorType obj(initial, f);

        Verify::AreEqualLogOnError(expected, obj.IsEmpty, L"IsEmpty");
    }
};

namespace Unit
{

namespace TestFilteredVectorSuite
{
struct Cases : TestFilteredVector
{
    void EmptyRange();
    void SingleElementTrue();
    void SingleElementFalse();
    void LeadingElementTrue();
    void LeadingElementFalse();
    void IntermediateElement();
    void ConstVector();
    void ClearEmpty();
    void RepeatedTraversalReflectsChangesToTheVector();
    void ClearWithNothingMatchingPredicate();
    void ClearWithEverythingMatchingPredicate();
    void ClearWithPartialMatch();
    void IsEmptyTest();
    void IsEmptyWithOnlyNonMatchingElements();
    void IsEmptyWithMixOfElements();
    void IsEmptyWithMatchingElemtents();
};

void Cases::EmptyRange()
{
    RunAndVerify({ }, { });
}

void Cases::SingleElementTrue()
{
    RunAndVerify({0}, {0});
}

void Cases::SingleElementFalse()
{
    RunAndVerify({ 1 }, {});
}

void Cases::LeadingElementTrue()
{
    RunAndVerify({ 0, 2, 4}, { 0, 2, 4});
}

void Cases::LeadingElementFalse()
{
    RunAndVerify({ 1, 2, 4}, { 2, 4});
}

void Cases::IntermediateElement()
{
    RunAndVerify({ 1, 2, 3, 4, 5, 7}, { 2, 4 });
}

void Cases::ConstVector()
{
    std::vector<int> initial;
    initial.push_back(0); initial.push_back(1);

    std::vector<int> expected;
    expected.push_back(0);

    Functor f;
    const FilteredVectorType obj(initial, f);

    std::vector<int> actual;
    for (auto const & item : obj.View())
    {
        actual.push_back(item);
    }

    Verify::Vector(expected, actual);
}

void Cases::ClearEmpty()
{
    ClearAndVerify({}, {});
}

void Cases::RepeatedTraversalReflectsChangesToTheVector()
{
    std::vector<int> values{1, 2, 4, 5};
    FilteredVectorType filtered(values, Functor{});
    auto const & readOnly = filtered;
    static_assert(std::is_same_v<decltype(readOnly.View().front()), int const &>);

    expect(readOnly.View().front() == 2) << fatal;
    values.front() = 0;
    expect(readOnly.View().front() == 0) << fatal;
    filtered.View().front() = 8;
    expect(values.front() == 8) << fatal;

    values.reserve(values.capacity() + 1);
    expect(readOnly.View().back() == 4) << fatal;

    filtered.Clear();
    expect(readOnly.IsEmpty) << fatal;
    values.push_back(6);
    expect(readOnly.View().front() == 6) << fatal;
}

void Cases::ClearWithNothingMatchingPredicate()
{
    ClearAndVerify({ 1, 3}, { 1, 3});
}

void Cases::ClearWithEverythingMatchingPredicate()
{
    ClearAndVerify({ 0, 2}, { });
}

void Cases::ClearWithPartialMatch()
{
    ClearAndVerify({ 1, 2, 3}, {1, 3});
}

void Cases::IsEmptyTest()
{
    VerifyIsEmpty({}, true);
}

void Cases::IsEmptyWithOnlyNonMatchingElements()
{
    VerifyIsEmpty({1, 3}, true);
}

void Cases::IsEmptyWithMixOfElements()
{
    VerifyIsEmpty({ 1, 2, 0 }, false);
}

void Cases::IsEmptyWithMatchingElemtents()
{
    VerifyIsEmpty({ 0 }, false);
}

static const boost::ut::suite<"Unit/TestFilteredVectorSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestFilteredVectorSuite/EmptyRange"_test = [] { Cases().EmptyRange(); };
    "Unit/TestFilteredVectorSuite/SingleElementTrue"_test = [] { Cases().SingleElementTrue(); };
    "Unit/TestFilteredVectorSuite/SingleElementFalse"_test = [] { Cases().SingleElementFalse(); };
    "Unit/TestFilteredVectorSuite/LeadingElementTrue"_test = [] { Cases().LeadingElementTrue(); };
    "Unit/TestFilteredVectorSuite/LeadingElementFalse"_test = [] { Cases().LeadingElementFalse(); };
    "Unit/TestFilteredVectorSuite/IntermediateElement"_test = [] { Cases().IntermediateElement(); };
    "Unit/TestFilteredVectorSuite/ConstVector"_test = [] { Cases().ConstVector(); };
    "Unit/TestFilteredVectorSuite/ClearEmpty"_test = [] { Cases().ClearEmpty(); };
    "Unit/TestFilteredVectorSuite/RepeatedTraversalReflectsChangesToTheVector"_test = [] { Cases().RepeatedTraversalReflectsChangesToTheVector(); };
    "Unit/TestFilteredVectorSuite/ClearWithNothingMatchingPredicate"_test = [] { Cases().ClearWithNothingMatchingPredicate(); };
    "Unit/TestFilteredVectorSuite/ClearWithEverythingMatchingPredicate"_test = [] { Cases().ClearWithEverythingMatchingPredicate(); };
    "Unit/TestFilteredVectorSuite/ClearWithPartialMatch"_test = [] { Cases().ClearWithPartialMatch(); };
    "Unit/TestFilteredVectorSuite/IsEmptyTest"_test = [] { Cases().IsEmptyTest(); };
    "Unit/TestFilteredVectorSuite/IsEmptyWithOnlyNonMatchingElements"_test = [] { Cases().IsEmptyWithOnlyNonMatchingElements(); };
    "Unit/TestFilteredVectorSuite/IsEmptyWithMixOfElements"_test = [] { Cases().IsEmptyWithMixOfElements(); };
    "Unit/TestFilteredVectorSuite/IsEmptyWithMatchingElemtents"_test = [] { Cases().IsEmptyWithMatchingElemtents(); };
};
}


}
