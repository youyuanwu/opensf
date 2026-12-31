// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Node.ServiceTypeUpdateTypes.h"
#include <cstdint>

import std;
import boost.ut;
import opensf.failover.ra.testing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Reliability::ReconfigurationAgentComponent::Node;
using namespace ServiceModel;
using namespace Common;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;

class TestServiceTypeUpdateStalenessChecker
{
protected:
    TestServiceTypeUpdateStalenessChecker() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestServiceTypeUpdateStalenessChecker() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    bool TryUpdateSeqNum(
        ServiceTypeIdentifier & serviceTypeId,
        std::uint64_t sequenceNumber);
    bool TryUpdateSeqNum(
        PartitionId & partitionId,
        std::uint64_t sequenceNumber);

    void AdvanceClock(int seconds);

    void PerformCleanup();

    TestClock clock_;
    TimeSpanConfigEntry keepDuration_;
    std::unique_ptr<ServiceTypeUpdateStalenessChecker> stalenessChecker_;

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
    stalenessChecker_ = std::make_unique<ServiceTypeUpdateStalenessChecker>(clock_, keepDuration_);

    return true;
}

bool TestServiceTypeUpdateStalenessChecker::TryUpdateSeqNum(
    ServiceTypeIdentifier & serviceTypeId,
    std::uint64_t sequenceNumber)
{
    return stalenessChecker_->TryUpdateServiceTypeSequenceNumber(serviceTypeId, sequenceNumber);
}

bool TestServiceTypeUpdateStalenessChecker::TryUpdateSeqNum(
    PartitionId & partitionId,
    std::uint64_t sequenceNumber)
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

namespace Unit
{

namespace TestServiceTypeUpdateStalenessCheckerSuite
{
struct Cases : TestServiceTypeUpdateStalenessChecker
{
    void ServiceType_Insert_New();
    void Partition_Insert_New();
    void ServiceType_Insert_OtherServiceType();
    void Partition_Insert_OtherServiceType();
    void ServiceType_Insert_HigherSeqNum();
    void Partition_Insert_HigherSeqNum();
    void ServiceType_Insert_LowerSeqNum();
    void Partition_Insert_LowerSeqNum();
    void ServiceType_Insert_EqualSeqNum();
    void Partition_Insert_EqualSeqNum();
    void ServiceType_Cleanup_NotExpired();
    void Partition_Cleanup_NotExpired();
    void ServiceType_Cleanup_Expired();
    void Partition_Cleanup_Expired();
    void ServiceType_Cleanup_SomeExpired();
    void Partition_Cleanup_SomeExpired();
};

void Cases::ServiceType_Insert_New()
{
    bool res = TryUpdateSeqNum(SP1, 0);
    expect(res) << fatal;
}

void Cases::Partition_Insert_New()
{
    bool res = TryUpdateSeqNum(SP1_FUID, 0);
    expect(res) << fatal;
}

void Cases::ServiceType_Insert_OtherServiceType()
{
    TryUpdateSeqNum(SP1, 0);

    bool res = TryUpdateSeqNum(SL1, 1);
    expect(res) << fatal;
}

void Cases::Partition_Insert_OtherServiceType()
{
    TryUpdateSeqNum(SP1_FUID, 0);

    bool res = TryUpdateSeqNum(SL1_FUID, 1);
    expect(res) << fatal;
}

void Cases::ServiceType_Insert_HigherSeqNum()
{
    TryUpdateSeqNum(SP1, 0);
    bool res = TryUpdateSeqNum(SP1, 1);
    expect(res) << fatal;
}

void Cases::Partition_Insert_HigherSeqNum()
{
    TryUpdateSeqNum(SP1_FUID, 0);
    bool res = TryUpdateSeqNum(SP1_FUID, 1);
    expect(res) << fatal;
}

void Cases::ServiceType_Insert_LowerSeqNum()
{
    TryUpdateSeqNum(SP1, 1);
    bool res = TryUpdateSeqNum(SP1, 0);
    expect(!(res)) << fatal;
}

void Cases::Partition_Insert_LowerSeqNum()
{
    TryUpdateSeqNum(SP1_FUID, 1);
    bool res = TryUpdateSeqNum(SP1_FUID, 0);
    expect(!(res)) << fatal;
}

void Cases::ServiceType_Insert_EqualSeqNum()
{
    TryUpdateSeqNum(SP1, 1);
    bool res = TryUpdateSeqNum(SP1, 1);
    expect(!(res)) << fatal;
}

void Cases::Partition_Insert_EqualSeqNum()
{
    TryUpdateSeqNum(SP1_FUID, 1);
    bool res = TryUpdateSeqNum(SP1_FUID, 1);
    expect(!(res)) << fatal;
}

void Cases::ServiceType_Cleanup_NotExpired()
{
    TryUpdateSeqNum(SP1, 1);

    PerformCleanup();

    bool res = TryUpdateSeqNum(SP1, 0);
    expect(!(res)) << fatal;
}

void Cases::Partition_Cleanup_NotExpired()
{
    TryUpdateSeqNum(SP1_FUID, 1);

    PerformCleanup();

    bool res = TryUpdateSeqNum(SP1_FUID, 0);
    expect(!(res)) << fatal;
}

void Cases::ServiceType_Cleanup_Expired()
{
    TryUpdateSeqNum(SP1, 1);

    AdvanceClock(KeepDuration + 1);
    PerformCleanup();

    bool res = TryUpdateSeqNum(SP1, 0);
    expect(res) << fatal;
}

void Cases::Partition_Cleanup_Expired()
{
    TryUpdateSeqNum(SP1_FUID, 1);

    AdvanceClock(KeepDuration + 1);
    PerformCleanup();

    bool res = TryUpdateSeqNum(SP1_FUID, 0);
    expect(res) << fatal;
}

void Cases::ServiceType_Cleanup_SomeExpired()
{
    TryUpdateSeqNum(SP1, 1);
    AdvanceClock(KeepDuration/2 + 1);

    TryUpdateSeqNum(SL1, 2);
    AdvanceClock(KeepDuration/2);

    // SP1 entry is (KeepDuration + 1) old
    // SL1 entry is (KeepDuration / 2) old
    PerformCleanup();

    bool res = TryUpdateSeqNum(SP1, 0);
    expect(res) << fatal;

    res = TryUpdateSeqNum(SL1, 0);
    expect(!(res)) << fatal;
}

void Cases::Partition_Cleanup_SomeExpired()
{
    TryUpdateSeqNum(SP1_FUID, 1);
    AdvanceClock(KeepDuration/2 + 1);

    TryUpdateSeqNum(SL1_FUID, 2);
    AdvanceClock(KeepDuration/2);

    // SP1 entry is (KeepDuration + 1) old
    // SL1 entry is (KeepDuration / 2) old
    PerformCleanup();

    bool res = TryUpdateSeqNum(SP1_FUID, 0);
    expect(res) << fatal;

    res = TryUpdateSeqNum(SL1_FUID, 0);
    expect(!(res)) << fatal;
}

static const boost::ut::suite<"Unit/TestServiceTypeUpdateStalenessCheckerSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestServiceTypeUpdateStalenessCheckerSuite/ServiceType_Insert_New"_test = [] { Cases().ServiceType_Insert_New(); };
    "Unit/TestServiceTypeUpdateStalenessCheckerSuite/Partition_Insert_New"_test = [] { Cases().Partition_Insert_New(); };
    "Unit/TestServiceTypeUpdateStalenessCheckerSuite/ServiceType_Insert_OtherServiceType"_test = [] { Cases().ServiceType_Insert_OtherServiceType(); };
    "Unit/TestServiceTypeUpdateStalenessCheckerSuite/Partition_Insert_OtherServiceType"_test = [] { Cases().Partition_Insert_OtherServiceType(); };
    "Unit/TestServiceTypeUpdateStalenessCheckerSuite/ServiceType_Insert_HigherSeqNum"_test = [] { Cases().ServiceType_Insert_HigherSeqNum(); };
    "Unit/TestServiceTypeUpdateStalenessCheckerSuite/Partition_Insert_HigherSeqNum"_test = [] { Cases().Partition_Insert_HigherSeqNum(); };
    "Unit/TestServiceTypeUpdateStalenessCheckerSuite/ServiceType_Insert_LowerSeqNum"_test = [] { Cases().ServiceType_Insert_LowerSeqNum(); };
    "Unit/TestServiceTypeUpdateStalenessCheckerSuite/Partition_Insert_LowerSeqNum"_test = [] { Cases().Partition_Insert_LowerSeqNum(); };
    "Unit/TestServiceTypeUpdateStalenessCheckerSuite/ServiceType_Insert_EqualSeqNum"_test = [] { Cases().ServiceType_Insert_EqualSeqNum(); };
    "Unit/TestServiceTypeUpdateStalenessCheckerSuite/Partition_Insert_EqualSeqNum"_test = [] { Cases().Partition_Insert_EqualSeqNum(); };
    "Unit/TestServiceTypeUpdateStalenessCheckerSuite/ServiceType_Cleanup_NotExpired"_test = [] { Cases().ServiceType_Cleanup_NotExpired(); };
    "Unit/TestServiceTypeUpdateStalenessCheckerSuite/Partition_Cleanup_NotExpired"_test = [] { Cases().Partition_Cleanup_NotExpired(); };
    "Unit/TestServiceTypeUpdateStalenessCheckerSuite/ServiceType_Cleanup_Expired"_test = [] { Cases().ServiceType_Cleanup_Expired(); };
    "Unit/TestServiceTypeUpdateStalenessCheckerSuite/Partition_Cleanup_Expired"_test = [] { Cases().Partition_Cleanup_Expired(); };
    "Unit/TestServiceTypeUpdateStalenessCheckerSuite/ServiceType_Cleanup_SomeExpired"_test = [] { Cases().ServiceType_Cleanup_SomeExpired(); };
    "Unit/TestServiceTypeUpdateStalenessCheckerSuite/Partition_Cleanup_SomeExpired"_test = [] { Cases().Partition_Cleanup_SomeExpired(); };
};
}


}
