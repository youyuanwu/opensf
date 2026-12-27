// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ContextTypes.h"
#include "Test.Utility.Upgrade.h"

import boost.ut;
import opensf.common.tracing;

using namespace std;
using namespace Common;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::Upgrade;
using namespace Reliability::ReconfigurationAgentComponent::Upgrade::ReliabilityUnitTest;

class TestUpgradeStateDescription
{
protected:
    void VerifyTimerState(
        Common::TimeSpan expected, 
        FailoverConfig & config,
        UpgradeStateDescription const & description, 
        wstring const & name)
    {
        Verify::IsTrue(description.IsTimer, wformatString("{0}: IsTimer", name));
        Verify::AreEqual(expected, description.GetRetryInterval(config), wformatString("{0}: IsTimer", name));
    }
};

namespace Unit
{

namespace TestUpgradeStateDescriptionSuite
{
struct Cases : TestUpgradeStateDescription
{
    void TimerStateWithConstantRetryInterval();
    void TimerStateWithVariableRetryInterva();
};

void Cases::TimerStateWithConstantRetryInterval()
{
    FailoverConfigContainer configContainer;
    TimeSpan timeout = TimeSpan::FromSeconds(5);
    UpgradeStateDescription desc(UpgradeStateName::Test1, timeout, UpgradeStateName::Test2, UpgradeStateCancelBehaviorType::NonCancellableWithImmediateRollback);
    VerifyTimerState(timeout, configContainer.Config, desc, L"Constant");
}

void Cases::TimerStateWithVariableRetryInterva()
{
    TimeSpan timeout = TimeSpan::FromSeconds(5);
    FailoverConfigContainer configContainer;
    configContainer.Config.RAUpgradeProgressCheckInterval = timeout;
        
    UpgradeStateDescription desc(
        UpgradeStateName::Test1, 
        [](FailoverConfig const & cfg)
        {
            return cfg.RAUpgradeProgressCheckInterval;
        }, 
        UpgradeStateName::Test2, 
        UpgradeStateCancelBehaviorType::NonCancellableWithImmediateRollback);

    VerifyTimerState(timeout, configContainer.Config, desc, L"Constant");
}

static const boost::ut::suite<"Unit/TestUpgradeStateDescriptionSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestUpgradeStateDescriptionSuite/TimerStateWithConstantRetryInterval"_test = [] { Cases().TimerStateWithConstantRetryInterval(); };
    "Unit/TestUpgradeStateDescriptionSuite/TimerStateWithVariableRetryInterva"_test = [] { Cases().TimerStateWithVariableRetryInterva(); };
};
}


}
