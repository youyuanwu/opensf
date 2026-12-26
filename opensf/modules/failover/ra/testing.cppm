module;

#include "Common/VariableArgument.h"
#include "Common/boost-taef.h"
#include "Common/DateTime.h"
#include "Common/Global.h"
#include "Common/Stopwatch.h"
#include "Common/StringUtility.h"
#include "Common/TextTraceWriter.h"
#include "Common/Utility.h"
#include "Reliability/Failover/FailoverPointers.h"
#include "Reliability/Failover/ra/Infrastructure.IClock.h"
#include "Reliability/Failover/ra/Infrastructure.Clock.h"
#include "Reliability/Failover/ra/Infrastructure.StateMachineAction.h"
#include "Reliability/Failover/ra/Infrastructure.StateMachineActionQueue.h"
#include "Reliability/Failover/ra/Infrastructure.UpdateContext.h"
#include "Reliability/Failover/ra/Infrastructure.StateUpdateContext.h"
#include "Reliability/Failover/ra/Storage.Api.OperationType.h"
#include "Reliability/Failover/ra/Infrastructure.CommitTypeDescription.h"
#include "Reliability/Failover/ra/Test.Utility.ConfigurationManager.h"
#include "Reliability/Failover/ra/Test.Utility.TestLog.h"
#include "Reliability/Failover/ra/Test.Utility.Verify.h"
#include "Reliability/Failover/ra/Test.Utility.Clock.h"
#include "Reliability/Failover/ra/Test.Utility.CommitTypeDescriptionUtility.h"
#include "Reliability/Failover/ra/Test.Utility.StubUpdateContext.h"
#include "Reliability/Failover/ra/Test.Utility.TestBase.h"

export module opensf.failover.ra.testing;

export namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest
{
    using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::ConfigurationManager;
    using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::TestBase;
    using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::TestClock;
    using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::TestLog;
    using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::Verify;
}
