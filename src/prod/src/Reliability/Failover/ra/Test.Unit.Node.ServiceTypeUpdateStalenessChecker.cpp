// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/boost-taef.h"
#include "Node.ServiceTypeUpdateTypes.h"

import std;
import opensf.failover.ra.testing;

using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Reliability::ReconfigurationAgentComponent::Node;
using namespace ServiceModel;
using namespace Common;
using namespace std;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;

class TestServiceTypeUpdateStalenessChecker
{
protected:
    TestServiceTypeUpdateStalenessChecker() { BOOST_REQUIRE(TestSetup()); }
    TEST_METHOD_SETUP(TestSetup);
    ~TestServiceTypeUpdateStalenessChecker() { BOOST_REQUIRE(TestCleanup()); }
    TEST_METHOD_CLEANUP(TestCleanup);

    bool TryUpdateSeqNum(
        ServiceTypeIdentifier & serviceTypeId,
        uint64 sequenceNumber);
    bool TryUpdateSeqNum(
        PartitionId & partitionId,
        uint64 sequenceNumber);

    void AdvanceClock(int seconds);

    void PerformCleanup();

    TestClock clock_;
    TimeSpanConfigEntry keepDuration_;
    unique_ptr<ServiceTypeUpdateStalenessChecker> stalenessChecker_;

    int KeepDuration;

    ServiceTypeIdentifier SP1;
    ServiceTypeIdentifier SL1;
    PartitionId SP1_FUID;
    PartitionId SL1_FUID;

};

bool TestServiceTypeUpdateStalenessChecker::TestSetup()
{
    ConfigurationManager().InitializeAssertConfig(false);
    KeepDuration = 10;
    ServicePackageIdentifier package(ApplicationIdentifier(L"AppType", 0), L"SP1");
    SP1 = ServiceTypeIdentifier(package, L"SP1_ST");
    SL1 = ServiceTypeIdentifier(package, L"SL1_ST");
    clock_.SetManualMode();
    keepDuration_.Test_SetValue(TimeSpan::FromSeconds(KeepDuration));
    stalenessChecker_ = make_unique<ServiceTypeUpdateStalenessChecker>(clock_, keepDuration_);

    return true;
}

bool TestServiceTypeUpdateStalenessChecker::TryUpdateSeqNum(
    ServiceTypeIdentifier & serviceTypeId,
    uint64 sequenceNumber)
{
    return stalenessChecker_->TryUpdateServiceTypeSequenceNumber(serviceTypeId, sequenceNumber);
}

bool TestServiceTypeUpdateStalenessChecker::TryUpdateSeqNum(
    PartitionId & partitionId,
    uint64 sequenceNumber)
{
    return stalenessChecker_->TryUpdatePartitionSequenceNumber(partitionId, sequenceNumber);
}

void TestServiceTypeUpdateStalenessChecker::AdvanceClock(int seconds)
{
    clock_.AdvanceTimeBySeconds(seconds);
}

void TestServiceTypeUpdateStalenessChecker::PerformCleanup()
{
    stalenessChecker_->PerformCleanup();
}

bool TestServiceTypeUpdateStalenessChecker::TestCleanup()
{
    stalenessChecker_.reset();
    return true;
}

BOOST_AUTO_TEST_SUITE(Unit)

BOOST_FIXTURE_TEST_SUITE(TestServiceTypeUpdateStalenessCheckerSuite, TestServiceTypeUpdateStalenessChecker)

BOOST_AUTO_TEST_CASE(ServiceType_Insert_New)
{
    bool res = TryUpdateSeqNum(SP1, 0);
    VERIFY_IS_TRUE(res);
}

BOOST_AUTO_TEST_CASE(Partition_Insert_New)
{
    bool res = TryUpdateSeqNum(SP1_FUID, 0);
    VERIFY_IS_TRUE(res);
}

BOOST_AUTO_TEST_CASE(ServiceType_Insert_OtherServiceType)
{
    TryUpdateSeqNum(SP1, 0);

    bool res = TryUpdateSeqNum(SL1, 1);
    VERIFY_IS_TRUE(res);
}

BOOST_AUTO_TEST_CASE(Partition_Insert_OtherServiceType)
{
    TryUpdateSeqNum(SP1_FUID, 0);

    bool res = TryUpdateSeqNum(SL1_FUID, 1);
    VERIFY_IS_TRUE(res);
}

BOOST_AUTO_TEST_CASE(ServiceType_Insert_HigherSeqNum)
{
    TryUpdateSeqNum(SP1, 0);
    bool res = TryUpdateSeqNum(SP1, 1);
    VERIFY_IS_TRUE(res);
}

BOOST_AUTO_TEST_CASE(Partition_Insert_HigherSeqNum)
{
    TryUpdateSeqNum(SP1_FUID, 0);
    bool res = TryUpdateSeqNum(SP1_FUID, 1);
    VERIFY_IS_TRUE(res);
}

BOOST_AUTO_TEST_CASE(ServiceType_Insert_LowerSeqNum)
{
    TryUpdateSeqNum(SP1, 1);
    bool res = TryUpdateSeqNum(SP1, 0);
    VERIFY_IS_FALSE(res);
}

BOOST_AUTO_TEST_CASE(Partition_Insert_LowerSeqNum)
{
    TryUpdateSeqNum(SP1_FUID, 1);
    bool res = TryUpdateSeqNum(SP1_FUID, 0);
    VERIFY_IS_FALSE(res);
}

BOOST_AUTO_TEST_CASE(ServiceType_Insert_EqualSeqNum)
{
    TryUpdateSeqNum(SP1, 1);
    bool res = TryUpdateSeqNum(SP1, 1);
    VERIFY_IS_FALSE(res);
}

BOOST_AUTO_TEST_CASE(Partition_Insert_EqualSeqNum)
{
    TryUpdateSeqNum(SP1_FUID, 1);
    bool res = TryUpdateSeqNum(SP1_FUID, 1);
    VERIFY_IS_FALSE(res);
}

BOOST_AUTO_TEST_CASE(ServiceType_Cleanup_NotExpired)
{
    TryUpdateSeqNum(SP1, 1);

    PerformCleanup();

    bool res = TryUpdateSeqNum(SP1, 0);
    VERIFY_IS_FALSE(res);
}

BOOST_AUTO_TEST_CASE(Partition_Cleanup_NotExpired)
{
    TryUpdateSeqNum(SP1_FUID, 1);

    PerformCleanup();

    bool res = TryUpdateSeqNum(SP1_FUID, 0);
    VERIFY_IS_FALSE(res);
}

BOOST_AUTO_TEST_CASE(ServiceType_Cleanup_Expired)
{
    TryUpdateSeqNum(SP1, 1);

    AdvanceClock(KeepDuration + 1);
    PerformCleanup();

    bool res = TryUpdateSeqNum(SP1, 0);
    VERIFY_IS_TRUE(res);
}

BOOST_AUTO_TEST_CASE(Partition_Cleanup_Expired)
{
    TryUpdateSeqNum(SP1_FUID, 1);

    AdvanceClock(KeepDuration + 1);
    PerformCleanup();

    bool res = TryUpdateSeqNum(SP1_FUID, 0);
    VERIFY_IS_TRUE(res);
}

BOOST_AUTO_TEST_CASE(ServiceType_Cleanup_SomeExpired)
{
    TryUpdateSeqNum(SP1, 1);
    AdvanceClock(KeepDuration/2 + 1);

    TryUpdateSeqNum(SL1, 2);
    AdvanceClock(KeepDuration/2);

    // SP1 entry is (KeepDuration + 1) old
    // SL1 entry is (KeepDuration / 2) old
    PerformCleanup();

    bool res = TryUpdateSeqNum(SP1, 0);
    VERIFY_IS_TRUE(res);

    res = TryUpdateSeqNum(SL1, 0);
    VERIFY_IS_FALSE(res);
}

BOOST_AUTO_TEST_CASE(Partition_Cleanup_SomeExpired)
{
    TryUpdateSeqNum(SP1_FUID, 1);
    AdvanceClock(KeepDuration/2 + 1);

    TryUpdateSeqNum(SL1_FUID, 2);
    AdvanceClock(KeepDuration/2);

    // SP1 entry is (KeepDuration + 1) old
    // SL1 entry is (KeepDuration / 2) old
    PerformCleanup();

    bool res = TryUpdateSeqNum(SP1_FUID, 0);
    VERIFY_IS_TRUE(res);

    res = TryUpdateSeqNum(SL1_FUID, 0);
    VERIFY_IS_FALSE(res);
}

BOOST_AUTO_TEST_SUITE_END()


BOOST_AUTO_TEST_SUITE_END()
