module;

#include "Reliability/Failover/ra/Test.Utility.ScenarioTypes.h"

export module opensf.failover.ra.scenarios;

// Parse delayed Boost and message templates while their definitions are visible.
template boost::unit_test::basic_cstring<char const>::basic_cstring(char const *);
template boost::basic_wrap_stringstream<char> & boost::operator<<(
    boost::basic_wrap_stringstream<char> &, char const &);

namespace Test = Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
namespace RA = Reliability::ReconfigurationAgentComponent;
template RA::Infrastructure::EntityEntry<RA::FailoverUnit>::EntityEntry(
    Reliability::FailoverUnitId const &, RA::Storage::Api::IKeyValueStoreSPtr const &);
template void Test::Verify::AreEqual(int const &, int const &);
template void Test::Verify::VectorStrictAsString(std::vector<std::wstring> const &, std::vector<std::wstring> const &);
template RA::FailoverUnitEntityExecutionContext &
    RA::Infrastructure::EntityExecutionContext::As<RA::FailoverUnitEntityExecutionContext>();
template void Test::RaToRapTransportStub::RequestReplyApiStub::FinishOperationWithSuccess(Transport::MessageUPtr &&);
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
template void Test::ScenarioTest::ProcessFMMessageAndDrain<Test::StateManagement::MessageType::NodeActivateRequest>(
    std::wstring const &);
template void Test::ScenarioTest::ValidateFmmMessage<Test::StateManagement::MessageType::NodeActivateReply>(
    std::wstring const &);
template void Test::ScenarioTest::ValidateRAMessage<Test::StateManagement::MessageType::GetLSNReply>(
    uint64, std::wstring const &, std::wstring const &);
template Reliability::ReplicaMessageBody Test::ScenarioTest::ReadObject<Reliability::ReplicaMessageBody>(
    std::wstring const &, std::wstring const &);
template Test::StateManagement::ReplicaAndNodeId Test::StateManagement::Reader::ReadHelper(
    std::wstring const &);
template void Test::ScenarioTest::ProcessRequestReceiverContextAndDrain<Test::StateManagement::MessageType::DeployedServiceReplicaQueryRequest>(
    std::wstring const &, std::wstring const &);
template void Test::ScenarioTest::ValidateRequestReceiverContextReply<Test::StateManagement::MessageType::DeployedServiceReplicaQueryResult>(
    std::wstring const &, std::wstring const &);
template void Test::ScenarioTest::ValidateRAPRequestReplyMessage<Test::StateManagement::MessageType::ProxyDeployedServiceReplicaDetailQueryRequest>(
    std::wstring const &, std::wstring const &);

export using ::DefaultActivityId;

export namespace ServiceModel
{
    using ::ServiceModel::ApplicationIdentifier;
    using ::ServiceModel::FabricUpgradeSpecification;
    using ::ServiceModel::ServicePackageVersionInstance;
}

export namespace Federation
{
    using ::Federation::NodeInstance;
}

export namespace Reliability
{
    using ::Reliability::Epoch;
    using ::Reliability::FailoverConfig;
    using ::Reliability::FailoverManagerId;
    using ::Reliability::FailoverUnitId;
    using ::Reliability::ReplicaMessageBody;
    using ::Reliability::ReplicaReplyMessageBody;
    using ::Reliability::ReplicaDescription;
    using ::Reliability::ServiceDescription;
    using ::Reliability::UpgradeDescription;
    namespace ReplicaStates { using ::Reliability::ReplicaStates::Enum; }
    namespace ReconfigurationAgentComponent
    {
        using ::Reliability::ReconfigurationAgentComponent::FailoverUnit;
        using ::Reliability::ReconfigurationAgentComponent::FailoverUnitEntityExecutionContext;
        using ::Reliability::ReconfigurationAgentComponent::HealthReportReplica;
        using ::Reliability::ReconfigurationAgentComponent::MultipleReplicaCloseAsyncOperation;
        using ::Reliability::ReconfigurationAgentComponent::MultipleReplicaCloseAsyncOperationSPtr;
        using ::Reliability::ReconfigurationAgentComponent::MultipleReplicaCloseCompletionCheckAsyncOperation;
        using ::Reliability::ReconfigurationAgentComponent::MultipleReplicaCloseCompletionCheckAsyncOperationSPtr;
        using ::Reliability::ReconfigurationAgentComponent::ProxyUpdateServiceDescriptionReplyMessageBody;
        using ::Reliability::ReconfigurationAgentComponent::ReconfigurationAgent;
        using ::Reliability::ReconfigurationAgentComponent::ReconfigurationHealthState;
        using ::Reliability::ReconfigurationAgentComponent::ReconfigurationStuckDescriptorSPtr;
        using ::Reliability::ReconfigurationAgentComponent::ReconfigurationStuckHealthReportDescriptor;
        using ::Reliability::ReconfigurationAgentComponent::ReconfigurationStuckHealthReportDescriptorFactory;
        using ::Reliability::ReconfigurationAgentComponent::Replica;
        using ::Reliability::ReconfigurationAgentComponent::ReplicaCloseMode;
        namespace ReplicaStates { using enum ::Reliability::ReconfigurationAgentComponent::ReplicaStates::Enum; }
    }
    namespace ReconfigurationAgentComponent::Diagnostics
    {
        using ::Reliability::ReconfigurationAgentComponent::Diagnostics::CommitEntityPerformanceData;
        using ::Reliability::ReconfigurationAgentComponent::Diagnostics::ExecuteEntityJobItemListPerformanceData;
        using ::Reliability::ReconfigurationAgentComponent::Diagnostics::PerformanceCountersSPtr;
        using ::Reliability::ReconfigurationAgentComponent::Diagnostics::RAPerformanceCounters;
    }
    namespace ReconfigurationAgentComponent::Upgrade
    {
        using ::Reliability::ReconfigurationAgentComponent::Upgrade::CancelApplicationUpgradeContext;
        using ::Reliability::ReconfigurationAgentComponent::Upgrade::CancelFabricUpgradeContext;
    }
    namespace ReconfigurationAgentComponent::Infrastructure
    {
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::BackgroundWorkManagerWithRetry;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntityEntryBaseList;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntityEntryBaseSPtr;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntityExecutionContext;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntitySetIdentifier;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::HandlerParameters;
        namespace EntitySetName { using enum ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntitySetName::Enum; }
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::LocalFailoverUnitMapEntry;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::LockedFailoverUnitPtr;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::StateMachineActionQueue;
    }
    namespace ReconfigurationAgentComponent::ReliabilityUnitTest
    {
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::CommitTypeDescriptionUtility;
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::HealthSubsystemWrapperStub;
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::ReplicaStoreHolder;
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::ScenarioTest;
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::ScenarioTestUPtr;
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::ScenarioTestHolder;
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::ScenarioTestHolderUPtr;
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateMachineTestBase;
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::TestClock;
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::TestLog;
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::UnitTestContext;
        using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::Verify;

        namespace StateManagement
        {
            using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement::Default;
            using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement::ErrorLogger;
            using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement::ReadContext;
            using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement::Reader;
            using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement::ReaderImpl;
            using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement::ReplicaAndNodeId;
            using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement::SingleFTReadContext;
            namespace ReadOption { using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement::ReadOption::Enum; }
        }
        namespace StateItemHelper
        {
            using ::Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateItemHelper::PerformanceCounterHelper;
        }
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
