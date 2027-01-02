module;

#include "Common/AssertWF.h"
#include "Common/TraceEventContext.h"
#include "Common/FabricSerializer.h"
#include "Common/ConfigSettings.h"
#include "Common/FabricNodeConfig.h"
#include "Common/ProcessTerminationService.h"
#include "Common/SecurityFwd.h"
#include "Common/Path.h"
#include "Common/RootedObjectHolderT.h"
#include "Common/JobQueue.h"
#include "Common/CompletedAsyncOperation.h"
#include "Federation/SiteNodeTypes.h"
#include "Federation/SerializableWithActivation.h"
#include "Federation/GlobalStoreProvider.h"
#include "Federation/FederationSubsystem.h"
#include "Transport/IpcTypes.h"
#include "api/definitions/InterfacePointers.h"
#include "ktllogger/KtlLoggerPointers.h"
#include "Store/StoreType.h"
#include "Store/StoreFactoryParameters.h"
#include "Store/ILocalStore.h"
import opensf.fabrictypes.internal;
#include "ServiceModel/hosting2/HostingTypes.h"
#include "ServiceModel/ManifestTypes.h"
#include "ServiceModel/management/ImageStore/CopyFlag.h"
#include "Management/ImageStore/IImageStore.h"
#include "ServiceModel/ClientServerMessageBody.h"
#include "ServiceModel/management/CentralSecretService/SecretReference.h"
#include "ServiceModel/management/CentralSecretService/SecretReferencesDescription.h"
#include "ServiceModel/management/CentralSecretService/GetSecretsDescription.h"
#include "ServiceModel/management/CentralSecretService/Secret.h"
#include "ServiceModel/management/CentralSecretService/SecretsDescription.h"
#include "api/definitions/ISecretStoreClient.h"
#include "ServiceModel/ReplicationConfigTypes.h"
#include "Management/CentralSecretService/CentralSecretServiceConfig.h"
#include "ServiceModel/IPageContinuationToken.h"
#include "ServiceModel/ServiceModelPointers.h"
#include "ServiceModel/management/FileStoreService/StoreFileVersion.h"
#include "Management/FileStoreService/Utility.h"
#include "Management/FileStoreService/Constants.h"
#include "Management/FileStoreService/FileStoreServiceConfig.h"
#include "data/txnreplicator/TransactionalReplicatorPointers.h"
#include "Reliability/Failover/FailoverPointers.h"
#include "Reliability/Replication/ReplicationPointers.h"
#include "ServiceModel/HealthReportSendOptions.h"
#include "ktllogger/SharedLogSettingsTypes.h"
#include "Federation/FederationConfig.h"
#include "ServiceModel/HealthReportTypes.h"
#include "Store/IStoreFactory.h"
#include "client/HealthReportingTransport.h"
#include "client/IpcHealthReportingClient.h"
#include "data/logicallog/LogManagerTypes.h"
#include "ktllogger/KtlLoggerNode.h"
import opensf.common.com;
#include "Reliability/Replication/IReplicatorFactory.h"
#include "data/txnreplicator/ITransactionalReplicatorFactory.h"
namespace Hosting2 { class IApplicationHost; class IHostingSubsystem; class IRuntimeSharingHelper; }
#include "Reliability/Failover/ra/IReconfigurationAgentProxy.h"
#include "Management/NetworkInventoryManager/common/NIMCommon.h"
#include "Management/Common/ManagementConfig.h"
#include "ServiceModel/QueryArgumentMap.h"
#include "ServiceModel/Query/QueryNames.h"
#include "ServiceModel/Query/QueryType.h"
#include "ServiceModel/Query/QueryRequestMessageBody.h"
#include "client/ClientServerTransport/QueryAddressHeader.h"
#include "client/ClientServerTransport/ClientServerRequestMessage.h"
#include "client/ClientServerTransport/QueryTcpMessage.h"
#include "api/definitions/IClientFactory.h"
#include "Management/DnsService/config/DnsServiceConfig.h"
#include "Management/ResourceMonitor/config/ResourceMonitorServiceConfig.h"
#include "ServiceModel/management/HealthManager/SequenceStreamId.h"
#include "ServiceModel/management/HealthManager/SequenceStreamInformation.h"
#include "ServiceModel/management/HealthManager/GetSequenceStreamProgressMessageBody.h"
#include "ServiceModel/management/HealthManager/ReportHealthMessageBody.h"
#include "client/ClientServerTransport/HealthManagerTcpMessage.h"
#include "client/ClientConfig.h"
#include "client/INotificationClientSettings.h"
#include "client/FabricClientInternalSettingsHolder.h"
#include "client/HealthReportingComponent.h"
#include "ServiceModel/HostingQueryResults.h"
#include "api/definitions/QueryClientTypes.h"
#include "Management/ImageStore/ImageCacheConstants.h"
#include "ServiceModel/management/ImageStore/Constants.h"
#include "Management/ImageStore/ImageStoreFactory.h"
#include "Management/ImageStore/ImageStoreServiceConfig.h"
#include "Reliability/Failover/common/FailoverConfig.h"
#include "query/QueryAddressGenerator.h"
#include "query/QueryAddresses.h"
namespace Query { class QuerySpecification; using QuerySpecificationSPtr = std::shared_ptr<QuerySpecification>; }
#include "query/QueryMessageHandler.h"
#include "Reliability/LoadBalancing/PLBConfig.h"
#include "ServiceModel/modelV2/ModelV2Types.h"
#include "client/ClientServerTransport/NIMCreateNetworkMessageBody.h"
#include "Management/NetworkInventoryManager/common/NIMMessage.h"
#include "Reliability/Failover/IFederationWrapper.h"
#include "Reliability/Failover/IReliabilitySubsystem.h"
#include "Reliability/Failover/fm/BasicFailoverReplyMessageBody.h"
#include "Management/RepairManager/RepairTaskTypes.h"
#include "Management/RepairManager/ApproveRepairTaskMessageBody.h"
#include "Management/RepairManager/CancelRepairTaskMessageBody.h"
#include "Management/RepairManager/DeleteRepairTaskMessageBody.h"
#include "Management/RepairManager/UpdateRepairTaskMessageBody.h"
#include "Management/RepairManager/UpdateRepairTaskHealthPolicyMessageBody.h"
#include "api/definitions/IRepairManagementClient.h"

export module opensf.node.services;

export namespace Api
{
    using ::Api::IClientFactoryPtr;
    using ::Api::IQueryClientPtr;
    using ::Api::IRepairManagementClientPtr;
    using ::Api::ISecretStoreClientPtr;
}

export namespace Client
{
    using ::Client::HealthReportingComponent;
    using ::Client::ClientConfig;
    using ::Client::HealthReportingComponentSPtr;
    using ::Client::IpcHealthReportingClient;
    using ::Client::IpcHealthReportingClientSPtr;
}

export namespace ClientServerTransport
{
    using ::ClientServerTransport::HealthManagerTcpMessage;
    using ::ClientServerTransport::QueryTcpMessage;
}

export namespace DNS
{
    using ::DNS::DnsServiceConfig;
}

export namespace Data::Log
{
    using ::Data::Log::LogManager;
    using ::Data::Log::WriteToTextWriter;
}

export namespace Federation
{
    using ::Federation::FederationConfig;
    using ::Federation::FederationSubsystem;
    using ::Federation::FederationSubsystemSPtr;
    using ::Federation::NodeConfig;
    using ::Federation::OneWayReceiverContextUPtr;
    using ::Federation::RequestMessageHandler;
    using ::Federation::RequestReceiverContextUPtr;
}

export using ::KtlLogManager;

export namespace KtlLogger
{
    using ::KtlLogger::KtlLoggerNode;
    using ::KtlLogger::KtlLoggerNodeSPtr;
    using ::KtlLogger::SharedLogSettings;
    using ::KtlLogger::SharedLogSettingsSPtr;
}

export using ::LEASE_DURATION_TYPE;
export using ::LEASE_DURATION;
export using ::LEASE_DURATION_ACROSS_FAULT_DOMAIN;
export using ::TRANSPORT_LISTEN_ENDPOINT;

export namespace LeaseWrapper
{
    using ::LeaseWrapper::ILeasingApplication;
    using ::LeaseWrapper::LeaseAgent;
    using ::LeaseWrapper::LeaseAgentConfiguration;
    using ::LeaseWrapper::LeaseAgentInstance;
}

export namespace Store
{
    using ::Store::ILocalStore;
    using ::Store::IStoreFactory;
    using ::Store::StoreFactoryParameters;

    namespace StoreType
    {
        using ::Store::StoreType::Enum;
        using enum ::Store::StoreType::Enum;
    }
}

export namespace Management::CentralSecretService
{
    using ::Management::CentralSecretService::CentralSecretServiceConfig;
    using ::Management::CentralSecretService::GetSecretsDescription;
    using ::Management::CentralSecretService::Secret;
    using ::Management::CentralSecretService::SecretReference;
    using ::Management::CentralSecretService::SecretsDescription;
}

export namespace Management::FileStoreService
{
    using ::Management::FileStoreService::Constants;
    using ::Management::FileStoreService::FileStoreServiceConfig;
    using ::Management::FileStoreService::Utility;
}

export namespace Management::ImageCache
{
    using ::Management::ImageCache::Constants;
}

export namespace Management::ImageStore
{
    using ::Management::ImageStore::Constants;
    using ::Management::ImageStore::IImageStore;
    using ::Management::ImageStore::ImageStoreFactory;
    using ::Management::ImageStore::ImageStoreServiceConfig;
    using ::Management::ImageStore::ImageStoreUPtr;
}

export namespace Management::ImageStore::CopyFlag
{
    using ::Management::ImageStore::CopyFlag::Enum;
    using enum ::Management::ImageStore::CopyFlag::Enum;
}

export namespace Management
{
    using ::Management::ManagementConfig;
}

export namespace Management::NetworkInventoryManager
{
    using ::Management::NetworkInventoryManager::CreateNetworkMessageBody;
    using ::Management::NetworkInventoryManager::NIMMessage;
    using ::Management::NetworkInventoryManager::NetworkAllocationEntry;
    using ::Management::NetworkInventoryManager::NetworkAllocationEntrySPtr;
    using ::Management::NetworkInventoryManager::NetworkAllocationRequestMessage;
    using ::Management::NetworkInventoryManager::NetworkAllocationResponseMessage;
    using ::Management::NetworkInventoryManager::NetworkCreateRequestMessage;
    using ::Management::NetworkInventoryManager::NetworkCreateResponseMessage;
    using ::Management::NetworkInventoryManager::NetworkEnumerateRequestMessage;
    using ::Management::NetworkInventoryManager::NetworkEnumerateResponseMessage;
    using ::Management::NetworkInventoryManager::NetworkErrorCodeResponseMessage;
    using ::Management::NetworkInventoryManager::NetworkInventoryService;
    using ::Management::NetworkInventoryManager::NetworkRemoveRequestMessage;
    using ::Management::NetworkInventoryManager::PublishNetworkTablesMessageRequest;
    using ::Management::NetworkInventoryManager::PublishNetworkTablesRequestMessage;
}

export namespace Management::RepairManager
{
    using ::Management::RepairManager::ApproveRepairTaskMessageBody;
    using ::Management::RepairManager::CancelRepairTaskMessageBody;
    using ::Management::RepairManager::DeleteRepairTaskMessageBody;
    using ::Management::RepairManager::UpdateRepairTaskMessageBody;
    using ::Management::RepairManager::UpdateRepairTaskHealthPolicyMessageBody;
    using ::Management::RepairManager::ClusterRepairScopeIdentifier;
    using ::Management::RepairManager::RepairTask;
}

export namespace Management::RepairManager::RepairScopeIdentifierKind
{
    using ::Management::RepairManager::RepairScopeIdentifierKind::Enum;
    using enum ::Management::RepairManager::RepairScopeIdentifierKind::Enum;
    using ::Management::RepairManager::RepairScopeIdentifierKind::Trace;
}

export namespace Management::RepairManager::RepairTaskState
{
    using ::Management::RepairManager::RepairTaskState::Enum;
    using enum ::Management::RepairManager::RepairTaskState::Enum;
    using ::Management::RepairManager::RepairTaskState::EnumFromString;
    using ::Management::RepairManager::RepairTaskState::EnumToString;
    using ::Management::RepairManager::RepairTaskState::Trace;
    using ::Management::RepairManager::RepairTaskState::operator|;
}

export namespace Management::RepairManager::RepairTaskResult
{
    using ::Management::RepairManager::RepairTaskResult::EnumFromString;
    using ::Management::RepairManager::RepairTaskResult::EnumToString;
}

export namespace Management::RepairManager::RepairTaskHealthCheckState
{
    using ::Management::RepairManager::RepairTaskHealthCheckState::EnumFromString;
    using ::Management::RepairManager::RepairTaskHealthCheckState::EnumToString;
}

export namespace Query
{
    using ::Query::QueryAddresses;
    using ::Query::QueryMessageHandler;
    using ::Query::QuerySpecification;
    using ::Query::QuerySpecificationSPtr;
}

export namespace Reliability
{
    using ::Reliability::BasicFailoverReplyMessageBody;
    using ::Reliability::FailoverConfig;
    using ::Reliability::IReliabilitySubsystem;
}

export namespace Reliability::LoadBalancingComponent
{
    using ::Reliability::LoadBalancingComponent::PLBConfig;
}

export namespace Reliability::ReconfigurationAgentComponent
{
    using ::Reliability::ReconfigurationAgentComponent::IReconfigurationAgentProxy;
    using ::Reliability::ReconfigurationAgentComponent::IReconfigurationAgentProxyUPtr;
    using ::Reliability::ReconfigurationAgentComponent::ReconfigurationAgentProxyConstructorParameters;
    using ::Reliability::ReconfigurationAgentComponent::ReconfigurationAgentProxyFactory;
}

export namespace Reliability::ReplicationComponent
{
    using ::Reliability::ReplicationComponent::IReplicatorFactory;
    using ::Reliability::ReplicationComponent::IReplicatorFactoryUPtr;
    using ::Reliability::ReplicationComponent::ReplicatorFactoryConstructorParameters;
    using ::Reliability::ReplicationComponent::ReplicatorFactoryFactory;
}

export namespace ResourceMonitor
{
    using ::ResourceMonitor::ResourceMonitorServiceConfig;
}

export namespace TxnReplicator
{
    using ::TxnReplicator::ITransactionalReplicatorFactory;
    using ::TxnReplicator::ITransactionalReplicatorFactoryUPtr;
    using ::TxnReplicator::TransactionalReplicatorFactoryConstructorParameters;
    using ::TxnReplicator::TransactionalReplicatorFactoryFactory;
}

export namespace ktl
{
    using ::ktl::CancellationToken;
}
