// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Stopwatch.h"
#include <cstdint>

import std;
import boost.ut;
import opensf.failover.ra.infrastructure;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;
using namespace Common;


class TestExpiringMap
{
protected:
    TestExpiringMap() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestExpiringMap() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    void Insert(int key, int value, std::int64_t timeTicks) const;
    void Assign(int key, int value, std::int64_t timeTicks) const;
    void PerformCleanup(std::int64_t timeTicks) const;

    void VerifyValue(int key, int value) const;
    void VerifyNotInMap(int key) const;

    std::unique_ptr<ExpiringMap<int, int>> map_;
};

bool TestExpiringMap::TestSetup()
{
    map_ = std::make_unique<ExpiringMap<int, int>>();

    return true;
}

void TestExpiringMap::Insert(int key, int value, std::int64_t timeTicks) const
{
    auto it = map_->insert(std::make_pair(key, value), StopwatchTime(timeTicks));
}

void TestExpiringMap::Assign(int key, int value, std::int64_t timeTicks) const
{
    auto it = map_->insert_or_assign(key, value, StopwatchTime(timeTicks));
}

void TestExpiringMap::PerformCleanup(std::int64_t timeTicks) const
{
    map_->PerformCleanup(StopwatchTime(timeTicks));
}

void TestExpiringMap::VerifyValue(int key, int value) const
{
    auto it = map_->find(key);
    expect(value == it->second.first) << fatal;
}

void TestExpiringMap::VerifyNotInMap(int key) const
{
    auto it = map_->find(key);
    expect(map_->end() == it) << fatal;
}

bool TestExpiringMap::TestCleanup()
{
    return true;
}

namespace Unit
{

namespace TestExpiringMapSuite
{
struct Cases : TestExpiringMap
{
    void InsertNew_Value();
    void InsertNew_Cleanup();
    void InsertNew_NoCleanup();
    void AssignNew_Value();
    void AssignNew_Cleanup();
    void AssignNew_NoCleanup();
    void AssignExisting_Value();
    void AssignExisting_Cleanup();
    void AssignExisting_NoCleanup();
};

void Cases::InsertNew_Value()
{
    Insert(1, 2, 0);
    VerifyValue(1, 2);
}

void Cases::InsertNew_Cleanup()
{
    Insert(1, 2, 0);
    PerformCleanup(1);
    VerifyNotInMap(1);
}

void Cases::InsertNew_NoCleanup()
{
    Insert(1, 2, 10);
    PerformCleanup(1);
    VerifyValue(1, 2);
}

void Cases::AssignNew_Value()
{
    Assign(1, 2, 0);
    VerifyValue(1, 2);
}

void Cases::AssignNew_Cleanup()
{
    Assign(1, 2, 0);
    PerformCleanup(1);
    VerifyNotInMap(1);
}

void Cases::AssignNew_NoCleanup()
{
    Assign(1, 2, 10);
    PerformCleanup(1);
    VerifyValue(1, 2);
}

void Cases::AssignExisting_Value()
{
    Assign(1, 2, 0);
    Assign(1, 5, 0);

    VerifyValue(1, 5);
}

void Cases::AssignExisting_Cleanup()
{
    Assign(1, 2, 0);
    Assign(1, 5, 5);

    PerformCleanup(10);
    VerifyNotInMap(1);
}

void Cases::AssignExisting_NoCleanup()
{
    Assign(1, 2, 0);
    Assign(1, 5, 15);

    PerformCleanup(10);
    VerifyValue(1, 5);
}

static const boost::ut::suite<"Unit/TestExpiringMapSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestExpiringMapSuite/InsertNew_Value"_test = [] { Cases().InsertNew_Value(); };
    "Unit/TestExpiringMapSuite/InsertNew_Cleanup"_test = [] { Cases().InsertNew_Cleanup(); };
    "Unit/TestExpiringMapSuite/InsertNew_NoCleanup"_test = [] { Cases().InsertNew_NoCleanup(); };
    "Unit/TestExpiringMapSuite/AssignNew_Value"_test = [] { Cases().AssignNew_Value(); };
    "Unit/TestExpiringMapSuite/AssignNew_Cleanup"_test = [] { Cases().AssignNew_Cleanup(); };
    "Unit/TestExpiringMapSuite/AssignNew_NoCleanup"_test = [] { Cases().AssignNew_NoCleanup(); };
    "Unit/TestExpiringMapSuite/AssignExisting_Value"_test = [] { Cases().AssignExisting_Value(); };
    "Unit/TestExpiringMapSuite/AssignExisting_Cleanup"_test = [] { Cases().AssignExisting_Cleanup(); };
    "Unit/TestExpiringMapSuite/AssignExisting_NoCleanup"_test = [] { Cases().AssignExisting_NoCleanup(); };
};
}

}
