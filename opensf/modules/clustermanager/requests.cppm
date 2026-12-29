module;

#include "Common/TextTraceWriter.h"
#include "Management/ClusterManager/ClusterReplicaTypes.h"

export module opensf.clustermanager.requests;

// Force Clang to parse these delayed template bodies before writing the module.
template void Common::TextTraceWriter::operator()(Common::StringLiteral, Common::StringLiteral, Common::ErrorCode const &) const;
template bool Transport::Message::GetBody(Common::NamingUri &);
template bool Transport::MessageHeaders::TryGetAndRemoveHeader(
    ClientServerTransport::CreateComposeDeploymentRequestHeader &);
template bool Transport::MessageHeaders::TryReadFirst(Transport::RequestInstanceHeader &);
template Transport::MessageUPtr Management::ClusterManager::ClusterManagerMessage::GetClientOperationSuccess(
    Management::ClusterManager::ApplicationUpgradeStatusDescription const &);
template class Store::ReplicaActivityTraceComponent<Common::TraceTaskCodes::ClusterManager>;

export namespace Common
{
    using ::Common::AsyncCallback;
    using ::Common::AsyncOperation;
    using ::Common::AsyncOperationSPtr;
    using ::Common::ByteBuffer;
    using ::Common::CompletedAsyncOperation;
    using ::Common::const_buffer;
    using ::Common::ErrorCode;
    using ::Common::FabricVersion;
    using ::Common::NamingUri;
    using ::Common::StringLiteral;
    using ::Common::TimeSpan;
}

export namespace Common::ErrorCodeValue
{
    using ::Common::ErrorCodeValue::ApplicationUpgradeInProgress;
    using ::Common::ErrorCodeValue::CMRequestAlreadyProcessing;
    using ::Common::ErrorCodeValue::FabricUpgradeInProgress;
    using ::Common::ErrorCodeValue::InfrastructureTaskInProgress;
    using ::Common::ErrorCodeValue::InvalidMessage;
    using ::Common::ErrorCodeValue::SingleInstanceApplicationUpgradeInProgress;
    using ::Common::ErrorCodeValue::Success;
}

export namespace Federation
{
    using ::Federation::RequestReceiverContextUPtr;
}

export namespace Transport
{
    using ::Transport::FabricActivityHeader;
    using ::Transport::MessageUPtr;
    using ::Transport::RequestInstanceHeader;
}

export namespace Transport::MessageHeaderId
{
    using ::Transport::MessageHeaderId::Enum;
}

export namespace Query
{
    using ::Query::QueryMessageHandlerUPtr;
}

export namespace ClientServerTransport
{
    using ::ClientServerTransport::CreateComposeDeploymentRequestHeader;
    using ::ClientServerTransport::CreateVolumeMessageBody;
    using ::ClientServerTransport::DeleteVolumeMessageBody;
    using ::ClientServerTransport::UpgradeComposeDeploymentRequestCompatibilityHeader;
    using ::ClientServerTransport::UpgradeComposeDeploymentRequestHeader;
    using ::ClientServerTransport::UpgradeComposeDeploymentRequestHeaderBase;
}

export namespace ServiceModel
{
    using ::ServiceModel::ComposeDeploymentUpgradeDescription;
    using ::ServiceModel::DeleteApplicationDescription;
}

export namespace Management::ClusterManager
{
    using ::Management::ClusterManager::ApplicationUpgradeDescription;
    using ::Management::ClusterManager::ApplicationUpgradeStatusDescription;
    using ::Management::ClusterManager::ClientRequestAsyncOperation;
    using ::Management::ClusterManager::ClientRequestSPtr;
    using ::Management::ClusterManager::ClusterManagerMessage;
    using ::Management::ClusterManager::ClusterManagerReplica;
    using ::Management::ClusterManager::CMEvents;
    using ::Management::ClusterManager::CreateApplicationMessageBody;
    using ::Management::ClusterManager::CreateApplicationResourceMessageBody;
    using ::Management::ClusterManager::CreateServiceFromTemplateMessageBody;
    using ::Management::ClusterManager::CreateServiceMessageBody;
    using ::Management::ClusterManager::DeleteApplicationMessageBody;
    using ::Management::ClusterManager::DeleteComposeDeploymentMessageBody;
    using ::Management::ClusterManager::DeleteServiceMessageBody;
    using ::Management::ClusterManager::DeleteSingleInstanceDeploymentMessageBody;
    using ::Management::ClusterManager::FabricUpgradeDescription;
    using ::Management::ClusterManager::FabricUpgradeStatusDescription;
    using ::Management::ClusterManager::InfrastructureTaskDescription;
    using ::Management::ClusterManager::MoveNextUpgradeDomainMessageBody;
    using ::Management::ClusterManager::ProvisionApplicationTypeDescription;
    using ::Management::ClusterManager::ProvisionFabricBody;
    using ::Management::ClusterManager::ReportUpgradeHealthMessageBody;
    using ::Management::ClusterManager::RollbackApplicationUpgradeMessageBody;
    using ::Management::ClusterManager::RollbackComposeDeploymentMessageBody;
    using ::Management::ClusterManager::ServiceModelTypeName;
    using ::Management::ClusterManager::ServiceModelVersion;
    using ::Management::ClusterManager::TaskInstance;
    using ::Management::ClusterManager::UnprovisionApplicationTypeDescription;
    using ::Management::ClusterManager::UpdateApplicationMessageBody;
    using ::Management::ClusterManager::UpdateApplicationUpgradeMessageBody;
    using ::Management::ClusterManager::UpdateFabricUpgradeMessageBody;
}
