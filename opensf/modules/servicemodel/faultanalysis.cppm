module;

#include "Serialization.h"

#include "../common/AsyncCallback.h"
#include "ServiceModel/management/FaultAnalysisService/FaultAnalysisTypes.h"
#include "ServiceModel/management/FaultAnalysisService/DataLossMode.h"
#include "ServiceModel/management/FaultAnalysisService/PartitionSelectorType.h"
#include "ServiceModel/management/FaultAnalysisService/QuorumLossMode.h"
#include "ServiceModel/management/FaultAnalysisService/RestartPartitionMode.h"
#include "ServiceModel/management/FaultAnalysisService/TestCommandProgressState.h"

export module opensf.servicemodel.faultanalysis;

export namespace Common
{
    using ::Common::Guid;
    using ::Common::NamingUri;
    using ::Common::TimeSpan;
}

export namespace Management::FaultAnalysisService
{
    using ::Management::FaultAnalysisService::CancelTestCommandDescription;
    using ::Management::FaultAnalysisService::CancelTestCommandMessageBody;
    using ::Management::FaultAnalysisService::GetInvokeDataLossProgressMessageBody;
    using ::Management::FaultAnalysisService::GetInvokeQuorumLossProgressMessageBody;
    using ::Management::FaultAnalysisService::GetNodeTransitionProgressMessageBody;
    using ::Management::FaultAnalysisService::GetRestartPartitionProgressMessageBody;
    using ::Management::FaultAnalysisService::InvokeDataLossMessageBody;
    using ::Management::FaultAnalysisService::InvokeQuorumLossMessageBody;
    using ::Management::FaultAnalysisService::RestartPartitionMessageBody;
    using ::Management::FaultAnalysisService::StartNodeTransitionMessageBody;
    using ::Management::FaultAnalysisService::DeployedCodePackageResult;
    using ::Management::FaultAnalysisService::InvokeDataLossDescription;
    using ::Management::FaultAnalysisService::InvokeDataLossProgress;
    using ::Management::FaultAnalysisService::InvokeDataLossResult;
    using ::Management::FaultAnalysisService::InvokeQuorumLossDescription;
    using ::Management::FaultAnalysisService::InvokeQuorumLossProgress;
    using ::Management::FaultAnalysisService::InvokeQuorumLossResult;
    using ::Management::FaultAnalysisService::MovePrimaryDescriptionUsingNodeName;
    using ::Management::FaultAnalysisService::MovePrimaryStatus;
    using ::Management::FaultAnalysisService::MoveSecondaryDescriptionUsingNodeName;
    using ::Management::FaultAnalysisService::MoveSecondaryStatus;
    using ::Management::FaultAnalysisService::NodeResult;
    using ::Management::FaultAnalysisService::NodeTransitionProgress;
    using ::Management::FaultAnalysisService::NodeTransitionResult;
    using ::Management::FaultAnalysisService::PartitionSelector;
    using ::Management::FaultAnalysisService::PrimaryMoveResult;
    using ::Management::FaultAnalysisService::RestartDeployedCodePackageDescriptionUsingNodeName;
    using ::Management::FaultAnalysisService::RestartDeployedCodePackageStatus;
    using ::Management::FaultAnalysisService::RestartNodeStatus;
    using ::Management::FaultAnalysisService::RestartPartitionDescription;
    using ::Management::FaultAnalysisService::RestartPartitionProgress;
    using ::Management::FaultAnalysisService::RestartPartitionResult;
    using ::Management::FaultAnalysisService::SecondaryMoveResult;
    using ::Management::FaultAnalysisService::SelectedPartition;
    using ::Management::FaultAnalysisService::StartNodeDescriptionUsingNodeName;
    using ::Management::FaultAnalysisService::StartNodeStatus;
    using ::Management::FaultAnalysisService::StartNodeTransitionDescription;
    using ::Management::FaultAnalysisService::StopNodeDescriptionInternal;
    using ::Management::FaultAnalysisService::StopNodeDescriptionUsingNodeName;
    using ::Management::FaultAnalysisService::StopNodeStatus;

    namespace DataLossMode
    {
        using ::Management::FaultAnalysisService::DataLossMode::Enum;
        using enum ::Management::FaultAnalysisService::DataLossMode::Enum;
        using ::Management::FaultAnalysisService::DataLossMode::WriteToTextWriter;
        using ::Management::FaultAnalysisService::DataLossMode::FromPublicApi;
        using ::Management::FaultAnalysisService::DataLossMode::ToPublicApi;
    }

    namespace PartitionSelectorType
    {
        using ::Management::FaultAnalysisService::PartitionSelectorType::Enum;
        using enum ::Management::FaultAnalysisService::PartitionSelectorType::Enum;
        using ::Management::FaultAnalysisService::PartitionSelectorType::WriteToTextWriter;
        using ::Management::FaultAnalysisService::PartitionSelectorType::FromPublicApi;
        using ::Management::FaultAnalysisService::PartitionSelectorType::ToPublicApi;
        using ::Management::FaultAnalysisService::PartitionSelectorType::Trace;
    }

    namespace QuorumLossMode
    {
        using ::Management::FaultAnalysisService::QuorumLossMode::Enum;
        using enum ::Management::FaultAnalysisService::QuorumLossMode::Enum;
        using ::Management::FaultAnalysisService::QuorumLossMode::WriteToTextWriter;
        using ::Management::FaultAnalysisService::QuorumLossMode::FromPublicApi;
        using ::Management::FaultAnalysisService::QuorumLossMode::ToPublicApi;
    }

    namespace RestartPartitionMode
    {
        using ::Management::FaultAnalysisService::RestartPartitionMode::Enum;
        using enum ::Management::FaultAnalysisService::RestartPartitionMode::Enum;
        using ::Management::FaultAnalysisService::RestartPartitionMode::WriteToTextWriter;
        using ::Management::FaultAnalysisService::RestartPartitionMode::FromPublicApi;
        using ::Management::FaultAnalysisService::RestartPartitionMode::ToPublicApi;
    }

    namespace TestCommandProgressState
    {
        using ::Management::FaultAnalysisService::TestCommandProgressState::Enum;
        using enum ::Management::FaultAnalysisService::TestCommandProgressState::Enum;
        using ::Management::FaultAnalysisService::TestCommandProgressState::EnumFromString;
        using ::Management::FaultAnalysisService::TestCommandProgressState::EnumToString;
        using ::Management::FaultAnalysisService::TestCommandProgressState::WriteToTextWriter;
        using ::Management::FaultAnalysisService::TestCommandProgressState::FromPublicApi;
        using ::Management::FaultAnalysisService::TestCommandProgressState::ToPublicApi;
    }
}
