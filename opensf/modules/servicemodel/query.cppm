module;

#include "../common/AsyncCallback.h"
#include "Common/ActivityId.h"
#include "Common/EnumJsonSerializer.h"
#include "Common/FabricSerialization.h"
#include "Common/Global.h"
#include "Common/ISizeEstimator.h"
#include "Common/JsonReaderHelper.h"
#include "Common/JsonWriter.h"
#include "Common/NamingUri.h"
#include "Common/ScopedHeap.h"
#include "Common/StringCollection.h"
#include "ServiceModel/Constants.h"
#include "Common/FormatHandler.h"
#include "ServiceModel/ServiceModelPointers.h"
#include "ServiceModel/IPageContinuationToken.h"
#include "ServiceModel/federation/NodeId.h"
#include "ServiceModel/QueryResultMacroDefinitions.h"
#include "ServiceModel/store/ProviderKind.h"
#include "ServiceModel/store/MigrationPhase.h"
#include "ServiceModel/store/MigrationState.h"
#include "ServiceModel/store/MigrationQueryResult.h"
#include "ServiceModel/QueryArgumentMap.h"
#include "ServiceModel/QueryPagingDescription.h"
#include "ServiceModel/PagingStatus.h"
#include "ServiceModel/ClientServerMessageBody.h"
#include "ServiceModel/ListPager.h"
#include "ServiceModel/QueryResultHelpersEnum.h"
#include "ServiceModel/QueryResultListWrapperBase.h"
#include "ServiceModel/QueryResultListWrapper.h"
#include "ServiceModel/QueryResultWrapperString.h"
#include "ServiceModel/QueryResult.h"
#include "ServiceModel/ApplicationTypeQueryContinuationToken.h"
#include "ServiceModel/NetworkDescription.h"
#include "ServiceModel/NetworkApplicationQueryResult.h"
#include "ServiceModel/NetworkNodeQueryResult.h"
#include "ServiceModel/ApplicationNetworkQueryResult.h"
#include "ServiceModel/NetworkInformation.h"
#include "ServiceModel/DeleteNetworkDescription.h"
#include "ServiceModel/DeployedNetworkQueryResult.h"
#include "ServiceModel/DeployedNetworkCodePackageQueryResult.h"
#include "ServiceModel/ContainerInfoData.h"
#include "ServiceModel/ContainerInfoArgs.h"
#include "ServiceModel/ContainerInfoType.h"
#include "ServiceModel/ContainerInfoArgMap.h"
#include "ServiceModel/ApplicationNetworkQueryDescription.h"
#include "ServiceModel/ApplicationQueryDescription.h"
#include "ServiceModel/ApplicationTypeQueryDescription.h"
#include "ServiceModel/ComposeDeploymentStatusQueryDescription.h"
#include "ServiceModel/DeployedApplicationQueryDescription.h"
#include "ServiceModel/DeployedNetworkCodePackageQueryDescription.h"
#include "ServiceModel/DeployedNetworkQueryDescription.h"
#include "ServiceModel/NetworkApplicationQueryDescription.h"
#include "ServiceModel/NetworkNodeQueryDescription.h"
#include "ServiceModel/NetworkQueryDescription.h"
#include "ServiceModel/NodeQueryDescription.h"
#include "ServiceModel/ReplicasResourceQueryDescription.h"
#include "ServiceModel/ServiceQueryDescription.h"
#include "ServiceModel/SingleInstanceDeploymentQueryDescription.h"
#include "ServiceModel/LoadMetricInformation.h"
#include "ServiceModel/ClusterLoadInformationQueryResult.h"
#include "ServiceModel/NodeLoadMetricInformation.h"
#include "ServiceModel/NodeLoadInformationQueryResult.h"
#include "ServiceModel/ApplicationLoadMetricInformation.h"
#include "ServiceModel/ApplicationLoadInformationQueryResult.h"
#include "ServiceModel/UnplacedReplicaInformationQueryResult.h"
#include "ServiceModel/LoadMetricReport.h"
#include "ServiceModel/PartitionLoadInformationQueryResult.h"
#include "ServiceModel/ReplicaLoadInformationQueryResult.h"
#include "ServiceModel/ReplicatorStatusQueryResult.h"
#include "ServiceModel/ReplicaStatusQueryResult.h"
#include "ServiceModel/KeyValueStoreQueryResult.h"
#include "ServiceModel/RemoteReplicatorAcknowledgementDetail.h"
#include "ServiceModel/RemoteReplicatorAcknowledgementStatus.h"
#include "ServiceModel/RemoteReplicatorStatus.h"
#include "ServiceModel/ReplicatorQueueStatus.h"
#include "ServiceModel/PrimaryReplicatorStatusQueryResult.h"
#include "ServiceModel/SecondaryReplicatorStatusQueryResult.h"

export module opensf.servicemodel.query;

// Parse the delayed formatting overloads before importers instantiate them.
template std::wstring Common::detail::wformat_handler::operator()(
    std::wstring const &, ServiceModel::NetworkDescription const &) const;

export namespace Store
{
    using ::Store::MigrationQueryResult;
}

export namespace Common
{
    using ::Common::DateTime;
    using ::Common::Guid;
    using ::Common::NamingUri;
    using ::Common::TimeSpan;
    using ::Common::Uri;
}

export namespace Federation
{
    using ::Federation::NodeId;
}

export namespace ServiceModel
{
    using ::ServiceModel::QueryResult;
    using ::ServiceModel::QueryResultListWrapper;
    using ::ServiceModel::QueryResultListWrapperBase;
    using ::ServiceModel::QueryResultSerializationTypeActivator;
    namespace QueryResultHelpers
    {
        using ::ServiceModel::QueryResultHelpers::CreateNew;
        using ::ServiceModel::QueryResultHelpers::Enum;
        using ::ServiceModel::QueryResultHelpers::String;
    }
    using ::ServiceModel::ApplicationLoadInformationQueryResult;
    using ::ServiceModel::ApplicationLoadMetricInformation;
    using ::ServiceModel::ApplicationNetworkQueryDescription;
    using ::ServiceModel::ApplicationNetworkQueryResult;
    using ::ServiceModel::ApplicationQueryDescription;
    using ::ServiceModel::ApplicationTypeQueryContinuationToken;
    using ::ServiceModel::ApplicationTypeQueryDescription;
    using ::ServiceModel::ClusterLoadInformationQueryResult;
    using ::ServiceModel::ComposeDeploymentStatusQueryDescription;
    using ::ServiceModel::Constants;
    using ::ServiceModel::ContainerInfoArgMap;
    using ::ServiceModel::ContainerInfoArgs;
    using ::ServiceModel::ContainerInfoData;
    using ::ServiceModel::DeleteNetworkDescription;
    using ::ServiceModel::DeployedApplicationQueryDescription;
    using ::ServiceModel::DeployedNetworkCodePackageQueryDescription;
    using ::ServiceModel::DeployedNetworkCodePackageQueryResult;
    using ::ServiceModel::DeployedNetworkQueryDescription;
    using ::ServiceModel::DeployedNetworkQueryResult;
    using ::ServiceModel::KeyValueStoreQueryResult;
    using ::ServiceModel::LoadMetricInformation;
    using ::ServiceModel::LoadMetricReport;
    using ::ServiceModel::NetworkApplicationQueryDescription;
    using ::ServiceModel::NetworkApplicationQueryResult;
    using ::ServiceModel::NetworkDescription;
    using ::ServiceModel::NetworkInformation;
    using ::ServiceModel::NetworkNodeQueryDescription;
    using ::ServiceModel::NetworkNodeQueryResult;
    using ::ServiceModel::NetworkQueryDescription;
    using ::ServiceModel::NodeLoadInformationQueryResult;
    using ::ServiceModel::NodeLoadMetricInformation;
    using ::ServiceModel::NodeQueryDescription;
    using ::ServiceModel::PagingStatus;
    using ::ServiceModel::PagingStatusUPtr;
    using ::ServiceModel::PartitionLoadInformationQueryResult;
    using ::ServiceModel::PrimaryReplicatorStatusQueryResult;
    using ::ServiceModel::QueryArgumentMap;
    using ::ServiceModel::QueryPagingDescription;
    using ::ServiceModel::QueryPagingDescriptionUPtr;
    using ::ServiceModel::RemoteReplicatorAcknowledgementDetail;
    using ::ServiceModel::RemoteReplicatorAcknowledgementStatus;
    using ::ServiceModel::RemoteReplicatorStatus;
    using ::ServiceModel::ReplicaLoadInformationQueryResult;
    using ::ServiceModel::ReplicaStatusQueryResult;
    using ::ServiceModel::ReplicaStatusQueryResultSPtr;
    using ::ServiceModel::ReplicasResourceQueryDescription;
    using ::ServiceModel::ReplicatorQueueStatus;
    using ::ServiceModel::ReplicatorQueueStatusSPtr;
    using ::ServiceModel::ReplicatorStatusQueryResult;
    using ::ServiceModel::ReplicatorStatusQueryResultSPtr;
    using ::ServiceModel::SecondaryReplicatorStatusQueryResult;
    using ::ServiceModel::ServiceQueryDescription;
    using ::ServiceModel::SingleInstanceDeploymentQueryDescription;
    using ::ServiceModel::UnplacedReplicaInformationQueryResult;
}
