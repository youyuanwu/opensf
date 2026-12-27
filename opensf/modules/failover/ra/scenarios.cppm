module;

#include "Reliability/Failover/ra/Test.Utility.ScenarioTypes.h"

export module opensf.failover.ra.scenarios;

// Parse delayed Boost and message templates while their definitions are visible.
template boost::unit_test::basic_cstring<char const>::basic_cstring(char const *);
template boost::basic_wrap_stringstream<char> & boost::operator<<(
    boost::basic_wrap_stringstream<char> &, char const &);

namespace Test = Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
template void Test::ScenarioTest::ProcessRemoteRAMessageAndDrain<Test::StateManagement::MessageType::GetLSNReply>(
    uint64, std::wstring const &, std::wstring const &);
template void Test::ScenarioTest::ProcessFMMessageAndDrain<Test::StateManagement::MessageType::DoReconfiguration>(
    std::wstring const &, std::wstring const &);
template void Test::ScenarioTest::ProcessFMMessageAndDrain<Test::StateManagement::MessageType::PartitionNotificationReply>(
    std::wstring const &);
template void Test::ScenarioTest::ProcessFMMessage<Test::StateManagement::MessageType::ServiceTypeEnabledReply>(
    std::wstring const &);
template void Test::ScenarioTest::ValidateNoFMMessagesOfType<Test::StateManagement::MessageType::ServiceTypeEnabled>();
template void Test::ScenarioTest::ValidateFMMessage<Test::StateManagement::MessageType::ServiceTypeEnabled>(
    std::wstring const &);
template void Test::ScenarioTest::ValidateFMMessage<Test::StateManagement::MessageType::ReplicaEndpointUpdated>();
template void Test::ScenarioTest::ValidateFMMessage<Test::StateManagement::MessageType::DeleteReplicaReply>(
    std::wstring const &, std::wstring const &);
template void Test::ScenarioTest::ValidateRAPMessage<Test::StateManagement::MessageType::ReplicaClose>(
    std::wstring const &);
template void Test::ScenarioTest::ValidateRAPMessage<Test::StateManagement::MessageType::UpdateConfiguration>(
    std::wstring const &, std::wstring const &);
template void Test::ScenarioTest::ValidateRAMessage<Test::StateManagement::MessageType::DoReconfiguration>(uint64);
template void Test::ScenarioTest::ProcessRAPMessageAndDrain<Test::StateManagement::MessageType::UpdateConfigurationReply>(
    std::wstring const &, std::wstring const &);

export namespace Reliability
{
    using ::Reliability::FailoverConfig;
    namespace ReconfigurationAgentComponent
    {
        using ::Reliability::ReconfigurationAgentComponent::FailoverUnit;
        using ::Reliability::ReconfigurationAgentComponent::ReconfigurationAgent;
        using ::Reliability::ReconfigurationAgentComponent::ReplicaCloseMode;
    }
    namespace ReconfigurationAgentComponent::Infrastructure
    {
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::BackgroundWorkManagerWithRetry;
    }
    namespace ReconfigurationAgentComponent::ReliabilityUnitTest
    {
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::ScenarioTest;
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::ScenarioTestHolder;
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::ScenarioTestHolderUPtr;
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateMachineTestBase;
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::TestClock;
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::TestLog;
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::UnitTestContext;
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::Verify;

        namespace StateManagement::MessageType
        {
            using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement::MessageType::Enum;
            using enum ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement::MessageType::Enum;
        }
    }
}

export namespace ServiceModel::ServicePackageActivationMode
{
    using ::ServiceModel::ServicePackageActivationMode::ExclusiveProcess;
}
