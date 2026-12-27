// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceModel/reliability/failover/FailoverUnitIdTypes.h"

import boost.ut;
import opensf.common.formatting;
import opensf.failover.requests;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Reliability;
using namespace std;

class TestFailoverManagerId
{
protected:
    TestFailoverManagerId()
    {
        expect(TestSetup()) << fatal;
    }

    ~TestFailoverManagerId()
    {
        expect(TestCleanup()) << fatal;
    }

    bool TestSetup();
    bool TestCleanup();

private:
};

bool TestFailoverManagerId::TestSetup()
{
    return true;
}

bool TestFailoverManagerId::TestCleanup()
{
    return true;
}

void RunTest(FailoverManagerId const & fmId, Guid const & g, bool expected, wstring const & tag)
{
    expect(expected == fmId.IsOwnerOf(g)) << formatString(tag) << fatal;
    expect(expected == fmId.IsOwnerOf(FailoverUnitId(g))) << formatString("FTId Test: {0}", tag) << fatal;
}

namespace Unit
{

namespace TestFailoverManagerIdSuite
{
struct Cases : TestFailoverManagerId
{
    void FMPartitionIdIsOwnedByFmm();
};

void Cases::FMPartitionIdIsOwnedByFmm()
{
    Guid g;
    RunTest(*FailoverManagerId::Fmm, Reliability::Constants::FMServiceGuid, true, L"Fmm, Fmm");
    RunTest(*FailoverManagerId::Fmm, g, false, L"Fmm, other");

    RunTest(*FailoverManagerId::Fm, Reliability::Constants::FMServiceGuid, false, L"Fm, Fmm");
    RunTest(*FailoverManagerId::Fm, g, true, L"Fm, other");
}

static const boost::ut::suite<"Unit/TestFailoverManagerIdSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestFailoverManagerIdSuite/FMPartitionIdIsOwnedByFmm"_test = [] { Cases().FMPartitionIdIsOwnedByFmm(); };
};
}


}
