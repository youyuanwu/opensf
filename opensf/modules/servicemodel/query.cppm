module;

#include "Serialization.h"

#include "../common/AsyncCallback.h"
#include "Common/TraceEvent.h"
#include "ServiceModel/QueryTypes.h"

export module opensf.servicemodel.query;
import std;

template void Common::TraceEvent::AddField<std::wstring>(std::string const &);
template void ServiceModel::ListPager<ServiceModel::NetworkInformation>::SetPagingStatus(
    ServiceModel::PagingStatusUPtr &&);
using NetworkMap = std::map<std::wstring, ServiceModel::NetworkInformation>;
template std::pair<NetworkMap::iterator, bool> NetworkMap::insert(
    std::pair<std::wstring &&, ServiceModel::NetworkInformation &&> &&);
template NetworkMap::const_iterator NetworkMap::find(std::wstring const &) const;
template Serialization::Status FabricSerializationHelper::Write(std::unique_ptr<ServiceModel::NetworkInformation> &);
template Serialization::Status FabricSerializationHelper::Read(
    std::unique_ptr<ServiceModel::NetworkInformation> &, Serialization::FabricActivatorFunction);

// Parse the delayed formatting overloads before importers instantiate them.
template std::wstring Common::detail::wformat_handler::operator()(
    std::wstring const &, ServiceModel::NetworkDescription const &) const;

export namespace Store
{
    using ::Store::MigrationQueryResult;
}

export namespace Store::MigrationPhase
{
    using ::Store::MigrationPhase::EnumFromString;
    using ::Store::MigrationPhase::EnumToString;
}

export namespace Store::MigrationState
{
    using ::Store::MigrationState::EnumFromString;
    using ::Store::MigrationState::EnumToString;
}

export namespace Store::ProviderKind
{
    using ::Store::ProviderKind::EnumFromString;
    using ::Store::ProviderKind::EnumToString;
}

export namespace Common
{
    using ::Common::ActivityId;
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
    using ::ServiceModel::ListPager;
    using ::ServiceModel::MergedQueryListPager;
    using ::ServiceModel::QueryResult;
    using ::ServiceModel::QueryResultListWrapper;
    using ::ServiceModel::QueryResultListWrapperBase;
    using ::ServiceModel::QueryResultSerializationTypeActivator;
    namespace QueryResultHelpers
    {
        using ::ServiceModel::QueryResultHelpers::CreateNew;
        using ::ServiceModel::QueryResultHelpers::Enum;
        using enum ::ServiceModel::QueryResultHelpers::Enum;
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
