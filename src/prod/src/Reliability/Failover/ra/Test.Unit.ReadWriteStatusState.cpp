// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceModel/PublicFabricTypes.h"
#include "Common/EnumTrace.h"
#include "Common/ErrorCode.h"
#include "AccessStatus.h"
#include "AccessStatusType.h"

import boost.ut;
import opensf.failover.ra.lifecycle;
import opensf.failover.ra.testing;

using namespace Common;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;

class ReadWriteStatusStateTest
{
protected:
    bool TryUpdate(AccessStatus::Enum read, AccessStatus::Enum write)
    {
        return state_.TryUpdate(read, write);
    }

    void UpdateAndVerify(AccessStatus::Enum read, AccessStatus::Enum write, bool expected)
    {
        auto actual = TryUpdate(read, write);
        Verify::AreEqual(expected, actual, L"TryUpdate return value");
    }

    void Verify(AccessStatus::Enum readStatus, AccessStatus::Enum writeStatus)
    {
        VerifyReadStatus(readStatus);
        VerifyWriteStatus(writeStatus);
    }

    void VerifyWriteStatus(AccessStatus::Enum expected)
    {
        auto actual = Get(AccessStatusType::Write);
        Verify::AreEqual(expected, actual, L"WriteStatus");
    }

    void VerifyReadStatus(AccessStatus::Enum expected)
    {
        auto actual = Get(AccessStatusType::Read);
        Verify::AreEqual(expected, actual, L"ReadStatus");
    }

    AccessStatus::Enum Get(AccessStatusType::Enum type)
    {
        return Get(state_.Current, type);
    }

    static AccessStatus::Enum Get(ReadWriteStatusValue const &value, AccessStatusType::Enum type)
    {
        AccessStatus::Enum rv;        
        auto error = value.TryGet(type, rv);
        Verify::IsTrueLogOnError(error.IsSuccess(), L"Get cannot fail");
        return rv;
    }

    ReadWriteStatusState state_;
};

namespace Unit
{

namespace ReadWriteStatusStateTestSuite
{
struct Cases : ReadWriteStatusStateTest
{
    void InitialReadWriteStatusIsConsistent();
    void TryUpdateWithDifferentReadStatusReturnsTrue();
    void TryUpdateWithDifferentWriteStatusReturnsTrue();
    void MultipleReadStatusUpdate();
    void MultipleWriteStatusUpdate();
    void BothChangeAtTheSameTime();
    void CurrentAfterSuccessfulWriteUpdate();
    void CurrentAfterSuccessfulReadUpdate();
    void CurrentAfterNoChange();
};

void Cases::InitialReadWriteStatusIsConsistent()
{
    // This test verifies that the initial read/write status of a partition
    // Is the same as the initial read write status of the FUP
    ReadWriteStatusValue expected;
    VerifyReadStatus(Get(expected, AccessStatusType::Read));
    VerifyWriteStatus(Get(expected, AccessStatusType::Read));
}

void Cases::TryUpdateWithDifferentReadStatusReturnsTrue()
{
    UpdateAndVerify(AccessStatus::Granted, AccessStatus::NotPrimary, true);
}

void Cases::TryUpdateWithDifferentWriteStatusReturnsTrue()
{
    UpdateAndVerify(AccessStatus::NotPrimary, AccessStatus::Granted, true);
}

void Cases::MultipleReadStatusUpdate()
{
    TryUpdate(AccessStatus::Granted, AccessStatus::Granted);

    UpdateAndVerify(AccessStatus::NotPrimary, AccessStatus::Granted, true);
}

void Cases::MultipleWriteStatusUpdate()
{
    TryUpdate(AccessStatus::Granted, AccessStatus::Granted);

    UpdateAndVerify(AccessStatus::Granted, AccessStatus::NotPrimary, true);
}

void Cases::BothChangeAtTheSameTime()
{
    TryUpdate(AccessStatus::Granted, AccessStatus::Granted);

    UpdateAndVerify(AccessStatus::NotPrimary, AccessStatus::NotPrimary, true);
}

void Cases::CurrentAfterSuccessfulWriteUpdate()
{
    TryUpdate(AccessStatus::Granted, AccessStatus::Granted);

    TryUpdate(AccessStatus::Granted, AccessStatus::NotPrimary);

    Verify(AccessStatus::Granted, AccessStatus::NotPrimary);
}

void Cases::CurrentAfterSuccessfulReadUpdate()
{
    TryUpdate(AccessStatus::Granted, AccessStatus::Granted);

    TryUpdate(AccessStatus::NotPrimary, AccessStatus::Granted);

    Verify(AccessStatus::NotPrimary, AccessStatus::Granted);
}

void Cases::CurrentAfterNoChange()
{
    TryUpdate(AccessStatus::Granted, AccessStatus::Granted);

    TryUpdate(AccessStatus::Granted, AccessStatus::Granted);

    Verify(AccessStatus::Granted, AccessStatus::Granted);
}

static const boost::ut::suite<"Unit/ReadWriteStatusStateTestSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/ReadWriteStatusStateTestSuite/InitialReadWriteStatusIsConsistent"_test = [] { Cases().InitialReadWriteStatusIsConsistent(); };
    "Unit/ReadWriteStatusStateTestSuite/TryUpdateWithDifferentReadStatusReturnsTrue"_test = [] { Cases().TryUpdateWithDifferentReadStatusReturnsTrue(); };
    "Unit/ReadWriteStatusStateTestSuite/TryUpdateWithDifferentWriteStatusReturnsTrue"_test = [] { Cases().TryUpdateWithDifferentWriteStatusReturnsTrue(); };
    "Unit/ReadWriteStatusStateTestSuite/MultipleReadStatusUpdate"_test = [] { Cases().MultipleReadStatusUpdate(); };
    "Unit/ReadWriteStatusStateTestSuite/MultipleWriteStatusUpdate"_test = [] { Cases().MultipleWriteStatusUpdate(); };
    "Unit/ReadWriteStatusStateTestSuite/BothChangeAtTheSameTime"_test = [] { Cases().BothChangeAtTheSameTime(); };
    "Unit/ReadWriteStatusStateTestSuite/CurrentAfterSuccessfulWriteUpdate"_test = [] { Cases().CurrentAfterSuccessfulWriteUpdate(); };
    "Unit/ReadWriteStatusStateTestSuite/CurrentAfterSuccessfulReadUpdate"_test = [] { Cases().CurrentAfterSuccessfulReadUpdate(); };
    "Unit/ReadWriteStatusStateTestSuite/CurrentAfterNoChange"_test = [] { Cases().CurrentAfterNoChange(); };
};
}

}
