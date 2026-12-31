// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FabricCodeVersion.h"

import std;
import boost.ut;
import opensf.common.formatting;
import opensf.failover.ra.lifecycle;
import opensf.failover.ra.testing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::Upgrade;


class TestFabricCodeVersionClassifier
{
protected:
    void TestDeactivationInfo(std::wstring const & versionStr, bool expected);
};

void TestFabricCodeVersionClassifier::TestDeactivationInfo(std::wstring const & versionStr, bool expected)
{
	FabricCodeVersionClassifier classifier;
    FabricCodeVersion version;
    expect(FabricCodeVersion::TryParse(versionStr + L".0", version)) << fatal;
	bool actual = classifier.Classify(version).IsDeactivationInfoSupported;
	Verify::AreEqualLogOnError(expected, actual, wformatString("CodeVersion {0}", version));
}

namespace Unit
{

namespace TestFabricCodeVersionClassifierSuite
{
struct Cases : TestFabricCodeVersionClassifier
{
    void DeactivationInfoTest();
};

void Cases::DeactivationInfoTest()
{
    // Anything >= 4.0.1402 is supported
    TestDeactivationInfo(L"4.0.1403", true);
    TestDeactivationInfo(L"4.0.1402", true);
    TestDeactivationInfo(L"4.1.1", true);
    TestDeactivationInfo(L"5.0.1", true);

    // Anything below 4.0.1401 is not supported
    TestDeactivationInfo(L"4.0.1401", false);
    TestDeactivationInfo(L"4.0.116", false);
    TestDeactivationInfo(L"3.2.117", false);
    TestDeactivationInfo(L"3.1.1", false);
    TestDeactivationInfo(L"2.0.1", false);
}

static const boost::ut::suite<"Unit/TestFabricCodeVersionClassifierSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestFabricCodeVersionClassifierSuite/DeactivationInfoTest"_test = [] { Cases().DeactivationInfoTest(); };
};
}


}
