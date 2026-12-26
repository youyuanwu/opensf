module;

#include "../common/AsyncCallback.h"
#include "ServiceModel/management/FaultAnalysisService/FaultAnalysisTypes.h"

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
}
