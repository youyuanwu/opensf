module;

#include "../common/AsyncCallback.h"
#include "Naming/GatewayRequestTypes.h"
#include "Naming/ServiceAdminTypes.h"
#include "ServiceModel/federation/NodeIdGenerator.h"
#include "ServiceModel/SystemServiceApplicationNameHelper.h"
#include "ServiceModel/naming/NamingErrorCategories.h"
#include "client/ClientServerTransport/DeleteNameHeader.h"
#include "client/ClientServerTransport/ClientProtocolVersionHeader.h"
#include "Management/NetworkInventoryManager/common/NetworkInventoryManagerConfig.h"
#include "Naming/EntreeService.AdminRequestAsyncOperationBase.h"
#include "Naming/EntreeService.NamingRequestAsyncOperationBase.h"

export module opensf.naming.gateway;
import std;

// Parse delayed request, cache and callback templates before writing the module.
template bool Transport::Message::GetBody(Naming::RecoverPartitionMessageBody &);
template bool Transport::MessageHeaders::TryReadFirst(Naming::DeleteNameHeader &);
template bool Naming::GatewayPsdCache::TryRemove(std::wstring const &);
template bool Common::StringUtility::StartsWithCaseInsensitive(std::wstring const &, std::wstring const &);
template Common::TimedAsyncOperation * Common::AsyncOperation::End<Common::TimedAsyncOperation>(
    Common::AsyncOperationSPtr const &);
using BeginHandler = Naming::IGateway::BeginHandleGatewayRequestFunction;
template BeginHandler & BeginHandler::operator=(BeginHandler const &);

export namespace Common
{
    using ::Common::AsyncCallback;
    using ::Common::AsyncOperation;
    using ::Common::AsyncOperationSPtr;
    using ::Common::ErrorCode;
    using ::Common::NamingUri;
    using ::Common::StringLiteral;
    using ::Common::StringUtility;
    using ::Common::TimedAsyncOperation;
    using ::Common::TimeSpan;
}

export namespace Transport
{
    using ::Transport::MessageUPtr;
}

export namespace Federation
{
    using ::Federation::NodeId;
    using ::Federation::NodeIdGenerator;
}

export namespace Reliability
{
    using ::Reliability::ConsistencyUnitId;
    using ::Reliability::DeactivateNodesRequestMessageBody;
    using ::Reliability::GenerationNumber;
    using ::Reliability::NodeProgress;
    using ::Reliability::NodeDeactivationStatusReplyMessageBody;
    using ::Reliability::NodeDeactivationStatusRequestMessageBody;
    using ::Reliability::RemoveNodeDeactivationRequestMessageBody;
    using ::Reliability::ServiceTableEntry;
    using ::Reliability::UpdateServiceReplyMessageBody;
    using ::Reliability::VersionedCuid;
    namespace NodeDeactivationIntent
    {
        using ::Reliability::NodeDeactivationIntent::Enum;
        using ::Reliability::NodeDeactivationIntent::None;
        using ::Reliability::NodeDeactivationIntent::FromPublic;
    }
    namespace NodeDeactivationStatus { using ::Reliability::NodeDeactivationStatus::Enum; }
    namespace CacheMode { using ::Reliability::CacheMode::BypassCache; }
}

export namespace ServiceModel
{
    using ::ServiceModel::Constants;
    using ::ServiceModel::DeleteNetworkDescription;
    using ::ServiceModel::SystemServiceApplicationNameHelper;
    namespace ModelV2 { using ::ServiceModel::ModelV2::NetworkResourceDescription; }
}

export namespace Management::NetworkInventoryManager
{
    using ::Management::NetworkInventoryManager::CreateNetworkMessageBody;
    using ::Management::NetworkInventoryManager::DeleteNetworkMessageBody;
    using ::Management::NetworkInventoryManager::NetworkInventoryManagerConfig;
}

export namespace ClientServerTransport
{
    using ::ClientServerTransport::ClientProtocolVersionHeader;
    using ::ClientServerTransport::NamingTcpMessage;
    using ::ClientServerTransport::PingReplyMessageBody;
}

export namespace Naming
{
    using ::Naming::ActivateNodeMessageBody;
    using ::Naming::CreateServiceMessageBody;
    using ::Naming::DeactivateNodeMessageBody;
    using ::Naming::DeleteNameHeader;
    using ::Naming::DeleteServiceMessageBody;
    using ::Naming::DeleteSystemServiceMessageBody;
    using ::Naming::EntreeService;
    using ::Naming::EnumeratePropertiesRequest;
    using ::Naming::EnumeratePropertiesResult;
    using ::Naming::EnumerateSubNamesRequest;
    using ::Naming::EnumerateSubNamesResult;
    using ::Naming::GatewayDescription;
    using ::Naming::GatewayProperties;
    using ::Naming::IGateway;
    using ::Naming::NameExistsReplyMessageBody;
    using ::Naming::NamePropertyOperationBatch;
    using ::Naming::NamePropertyOperationBatchResult;
    using ::Naming::NamingErrorCategories;
    using ::Naming::NamingMessage;
    using ::Naming::NodeStateRemovedMessageBody;
    using ::Naming::RecoverPartitionMessageBody;
    using ::Naming::RecoverServicePartitionsMessageBody;
    using ::Naming::ResetPartitionLoadMessageBody;
    using ::Naming::ToggleVerboseServicePlacementHealthReportingMessageBody;
    using ::Naming::UpdateServiceRequestBody;
    using ::Naming::VersionedReplyBody;
}
