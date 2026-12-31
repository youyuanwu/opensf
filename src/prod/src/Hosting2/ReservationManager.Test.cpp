// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Hosting2/ReservationManager.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Hosting2;

const StringLiteral TraceType("ReservationManagerTest");

class ReservationManagerTest
{
protected:
    ReservationManagerTest() : manager_() { expect(Setup()) << fatal; }
    bool Setup();
    ~ReservationManagerTest() { expect(Cleanup()) << fatal; }
    bool Cleanup();

    std::list<unsigned int> *CreateIPs(int count, unsigned int start, unsigned int delta);
    void VerifyCounts(
        int added, int removed, 
        int expectedFree, int expectedReserved, int expectedAdded, int expectedRemoved);

    ReservationManager manager_;
};

namespace ReservationManagerTestSuite
{
struct Cases : ReservationManagerTest
{
    void InitialLoadTest();
    void UpdateLoadNoReservationsTest();
    void BasicReservationTest();
    void BasicReleaseTest();
    void ExhaustPoolTest();
    void ReserveSpecificTest();
    void ReserveReleaseCycleTest();
    void ForceConflictOnLoadUpdateTest();
};

void Cases::InitialLoadTest()
{
    std::list<unsigned int> *newIPs = this->CreateIPs(2, 1000, 1);
    std::unordered_set<std::wstring> conflicts;
    int added = -1;
    int removed = -1;

    VerifyCounts(added, removed, 0, 0, -1, -1);

    this->manager_.AddIPs(*newIPs, conflicts, added, removed);

    VerifyCounts(added, removed, 2, 0, 2, 0);

    delete newIPs;
}

void Cases::UpdateLoadNoReservationsTest()
{
    std::list<unsigned int> *firstIPs = this->CreateIPs(10, 1000, 10);
    std::unordered_set<std::wstring> conflicts;
    int added = -1;
    int removed = -1;

    this->manager_.AddIPs(*firstIPs, conflicts, added, removed);

    VerifyCounts(added, removed, 10, 0, 10, 0);

    // load exactly the same ones again

    this->manager_.AddIPs(*firstIPs, conflicts, added, removed);

    VerifyCounts(added, removed, 10, 0, 0, 0);

    // add a new IP into the set

    firstIPs->push_back(2000);

    this->manager_.AddIPs(*firstIPs, conflicts, added, removed);

    VerifyCounts(added, removed, 11, 0, 1, 0);

    // remove an IP from the set.

    unsigned int first = firstIPs->front();
    firstIPs->pop_front();
    firstIPs->pop_front();
    firstIPs->push_back(first);

    this->manager_.AddIPs(*firstIPs, conflicts, added, removed);

    VerifyCounts(added, removed, 10, 0, 0, 1);

    // both add and remove an IP from the set.

    first = firstIPs->front();
    firstIPs->pop_front();
    firstIPs->pop_front();
    firstIPs->push_back(first);
    firstIPs->push_back(3000);

    this->manager_.AddIPs(*firstIPs, conflicts, added, removed);

    VerifyCounts(added, removed, 10, 0, 1, 1);

    delete firstIPs;
}

void Cases::BasicReservationTest()
{
    std::list<unsigned int> *firstIPs = this->CreateIPs(10, 1000, 10);
    std::unordered_set<std::wstring> conflicts;
    int added = -1;
    int removed = -1;

    this->manager_.AddIPs(*firstIPs, conflicts, added, removed);

    // Reserve a single entry
    unsigned int ip;
    unsigned int ip2;

    bool result = this->manager_.Reserve(L"Test", ip);

    expect(result) << fatal;
    expect(this->manager_.FreeCount == 9) << fatal;
    expect(this->manager_.ReservedCount == 1) << fatal;
    expect(this->manager_.TotalCount == 10) << fatal;

    result = this->manager_.Reserve(L"Test", ip2);

    expect(result) << fatal;
    expect(ip == ip2) << fatal;
    expect(this->manager_.FreeCount == 9) << fatal;
    expect(this->manager_.ReservedCount == 1) << fatal;
    expect(this->manager_.TotalCount == 10) << fatal;

    delete firstIPs;
}

void Cases::BasicReleaseTest()
{
    std::list<unsigned int> *firstIPs = this->CreateIPs(10, 1000, 10);
    std::unordered_set<std::wstring> conflicts;
    int added = -1;
    int removed = -1;

    this->manager_.AddIPs(*firstIPs, conflicts, added, removed);

    // Reserve a single entry
    unsigned int ip;

    bool result = this->manager_.Reserve(L"Test", ip);

    expect(result) << fatal;
    expect(this->manager_.FreeCount == 9) << fatal;
    expect(this->manager_.ReservedCount == 1) << fatal;
    expect(this->manager_.TotalCount == 10) << fatal;

    // Try to release something else

    result = this->manager_.Release(L"Test2");

    expect(!(result)) << fatal;
    expect(this->manager_.FreeCount == 9) << fatal;
    expect(this->manager_.ReservedCount == 1) << fatal;
    expect(this->manager_.TotalCount == 10) << fatal;

    // Now release the actual reservation

    result = this->manager_.Release(L"Test");

    expect(result) << fatal;
    expect(this->manager_.FreeCount == 10) << fatal;
    expect(this->manager_.ReservedCount == 0) << fatal;
    expect(this->manager_.TotalCount == 10) << fatal;

    // Now do it again (expecting it to not be found this time)

    result = this->manager_.Release(L"Test");

    expect(!(result)) << fatal;
    expect(this->manager_.FreeCount == 10) << fatal;
    expect(this->manager_.ReservedCount == 0) << fatal;
    expect(this->manager_.TotalCount == 10) << fatal;

    delete firstIPs;
}

void Cases::ExhaustPoolTest()
{
    std::list<unsigned int> *firstIPs = this->CreateIPs(10, 1000, 10);
    std::unordered_set<std::wstring> conflicts;
    int added = -1;
    int removed = -1;

    std::set<unsigned int> returnedIPs;

    this->manager_.AddIPs(*firstIPs, conflicts, added, removed);

    unsigned int ip;
    for (int i = 0; i < 10; i++)
    {
        std::wstringstream name;
        name << L"Test" << i;
        bool result = this->manager_.Reserve(name.str(), ip);
        returnedIPs.insert(ip);
        expect(result) << fatal;
    }

    expect(returnedIPs.size() == 10) << fatal;
    expect(this->manager_.FreeCount == 0) << fatal;
    expect(this->manager_.ReservedCount == 10) << fatal;
    expect(this->manager_.TotalCount == 10) << fatal;

    bool exhaust = this->manager_.Reserve(L"ExhaustedIP", ip);

    expect(!(exhaust)) << fatal;
    expect(ip == ReservationManager::INVALID_IP) << fatal;

    expect(returnedIPs.size() == 10) << fatal;
    expect(this->manager_.FreeCount == 0) << fatal;
    expect(this->manager_.ReservedCount == 10) << fatal;
    expect(this->manager_.TotalCount == 10) << fatal;

    delete firstIPs;
}

void Cases::ReserveSpecificTest()
{
    std::list<unsigned int> *firstIPs = this->CreateIPs(10, 1000, 10);
    std::unordered_set<std::wstring> conflicts;
    int added = -1;
    int removed = -1;

    this->manager_.AddIPs(*firstIPs, conflicts, added, removed);

    // First, reserve something that exists

    bool result = this->manager_.ReserveSpecific(L"Case1", 1010);

    expect(result) << fatal;

    expect(this->manager_.FreeCount == 9) << fatal;
    expect(this->manager_.ReservedCount == 1) << fatal;
    expect(this->manager_.TotalCount == 10) << fatal;

    // Now, do it again and see that it is a no-op

    result = this->manager_.ReserveSpecific(L"Case1", 1010);

    expect(result) << fatal;

    expect(this->manager_.FreeCount == 9) << fatal;
    expect(this->manager_.ReservedCount == 1) << fatal;
    expect(this->manager_.TotalCount == 10) << fatal;

    // Now, try to get a different reservation on that IP and see the failure

    result = this->manager_.ReserveSpecific(L"Case2", 1010);

    expect(!(result)) << fatal;

    expect(this->manager_.FreeCount == 9) << fatal;
    expect(this->manager_.ReservedCount == 1) << fatal;
    expect(this->manager_.TotalCount == 10) << fatal;

    delete firstIPs;
}

void Cases::ReserveReleaseCycleTest()
{
    std::list<unsigned int> *firstIPs = this->CreateIPs(10, 1000, 10);
    std::unordered_set<std::wstring> conflicts;
    int added = -1;
    int removed = -1;

    this->manager_.AddIPs(*firstIPs, conflicts, added, removed);

    unsigned int ip;
    unsigned int ipMatch;

    bool result = this->manager_.Reserve(L"Test", ip);
    expect(result) << fatal;
    expect(this->manager_.FreeCount == 9) << fatal;
    expect(this->manager_.ReservedCount == 1) << fatal;
    expect(this->manager_.TotalCount == 10) << fatal;

    result = this->manager_.Release(L"Test");

    expect(result) << fatal;
    expect(this->manager_.FreeCount == 10) << fatal;
    expect(this->manager_.ReservedCount == 0) << fatal;
    expect(this->manager_.TotalCount == 10) << fatal;

    // Now cycle through reserve and release 9 times.  We should not see this
    // IP again during that loop.

    for (int i = 0; i < 9; i++)
    {
        result = this->manager_.Reserve(L"Test", ipMatch);
        expect(result) << fatal;
        expect(this->manager_.FreeCount == 9) << fatal;
        expect(this->manager_.ReservedCount == 1) << fatal;
        expect(this->manager_.TotalCount == 10) << fatal;

        result = this->manager_.Release(L"Test");

        expect(result) << fatal;
        expect(this->manager_.FreeCount == 10) << fatal;
        expect(this->manager_.ReservedCount == 0) << fatal;
        expect(this->manager_.TotalCount == 10) << fatal;

        expect(ip != ipMatch) << fatal;
    }

    // The first IP should now be the oldest, so try again and expect that
    // IP to match.

    result = this->manager_.Reserve(L"Test", ipMatch);
    expect(result) << fatal;
    expect(this->manager_.FreeCount == 9) << fatal;
    expect(this->manager_.ReservedCount == 1) << fatal;
    expect(this->manager_.TotalCount == 10) << fatal;

    result = this->manager_.Release(L"Test");

    expect(result) << fatal;
    expect(this->manager_.FreeCount == 10) << fatal;
    expect(this->manager_.ReservedCount == 0) << fatal;
    expect(this->manager_.TotalCount == 10) << fatal;

    expect(ip == ipMatch) << fatal;

    delete firstIPs;
}

void Cases::ForceConflictOnLoadUpdateTest()
{
    std::list<unsigned int> *firstIPs = this->CreateIPs(10, 1000, 10);
    std::unordered_set<std::wstring> conflicts;
    int added = -1;
    int removed = -1;

    this->manager_.AddIPs(*firstIPs, conflicts, added, removed);

    unsigned int ip;
    unsigned int ipMatch;

    bool result = this->manager_.Reserve(L"Test", ip);
    expect(result) << fatal;
    expect(ip == 1000) << fatal;
    expect(this->manager_.FreeCount == 9) << fatal;
    expect(this->manager_.ReservedCount == 1) << fatal;
    expect(this->manager_.TotalCount == 10) << fatal;

    // now update the ip list by removing the matching ip and adding
    // a new one.  Force the update, and verify that the reservation
    // is noticed as a conflict.

    firstIPs->pop_front();
    firstIPs->push_back(2000);

    this->manager_.AddIPs(*firstIPs, conflicts, added, removed);
    VerifyCounts(added, removed, 10, 0, 1, 1);
    expect(conflicts.find(L"Test") != conflicts.end()) << fatal;

    result = this->manager_.Reserve(L"Test", ipMatch);
    expect(result) << fatal;
    expect(ip != ipMatch) << fatal;
    expect(this->manager_.FreeCount == 9) << fatal;
    expect(this->manager_.ReservedCount == 1) << fatal;
    expect(this->manager_.TotalCount == 10) << fatal;

    delete firstIPs;
}

static const boost::ut::suite<"ReservationManagerTestSuite"> tests = []
{
    using boost::ut::operator""_test;
    "ReservationManagerTestSuite/InitialLoadTest"_test = [] { Cases().InitialLoadTest(); };
    "ReservationManagerTestSuite/UpdateLoadNoReservationsTest"_test = [] { Cases().UpdateLoadNoReservationsTest(); };
    "ReservationManagerTestSuite/BasicReservationTest"_test = [] { Cases().BasicReservationTest(); };
    "ReservationManagerTestSuite/BasicReleaseTest"_test = [] { Cases().BasicReleaseTest(); };
    "ReservationManagerTestSuite/ExhaustPoolTest"_test = [] { Cases().ExhaustPoolTest(); };
    "ReservationManagerTestSuite/ReserveSpecificTest"_test = [] { Cases().ReserveSpecificTest(); };
    "ReservationManagerTestSuite/ReserveReleaseCycleTest"_test = [] { Cases().ReserveReleaseCycleTest(); };
    "ReservationManagerTestSuite/ForceConflictOnLoadUpdateTest"_test = [] { Cases().ForceConflictOnLoadUpdateTest(); };
};
}

std::list<unsigned int> *ReservationManagerTest::CreateIPs(int count, unsigned int start, unsigned int delta)
{
    auto result = new std::list<unsigned int>();
    unsigned int ip = start;

    for (int i = 0; i < count; i++)
    {
        result->push_back(ip);
        ip += delta;
    }

    return result;
}

void ReservationManagerTest::VerifyCounts(
    int added, int removed, 
    int expectedFree, int expectedReserved, int expectedAdded, int expectedRemoved)
{
    expect(this->manager_.FreeCount == expectedFree) << fatal;
    expect(this->manager_.ReservedCount == expectedReserved) << fatal;
    expect(this->manager_.TotalCount == expectedFree + expectedReserved) << fatal;
    expect(added == expectedAdded) << fatal;
    expect(removed == expectedRemoved) << fatal;
}

bool ReservationManagerTest::Setup()
{
    return true;
}

bool ReservationManagerTest::Cleanup()
{
    return true;
}
