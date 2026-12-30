#pragma once

#include "Common/ActivityDescription.h"
#include "Common/ComponentRoot.h"
#include "Common/ProcessTerminationService.h"
#include "Common/RootedObject.h"
#include "Common/TraceCorrelatedEvent.h"
#include "Federation/FederationPointers.h"
#include "Hosting2/HostingPointerTypes.h"
#include "Store/StorePointers.h"
#include "Transport/DatagramTypes.h"
#include "Transport/MessageTypes.h"
#include "Transport/UnreliableTransport.h"
#include "ktllogger/KtlLoggerPointers.h"
#include "Reliability/Failover/common/UpgradeTypes.h"
#include "ServiceModel/reliability/failover/FaultType.h"
#include "Infrastructure.SchedulingTypes.h"
#include "Infrastructure.EventTypes.h"

namespace Transport
{
    class IpcServer;
    class IpcReceiverContext;
    using IpcReceiverContextUPtr = std::unique_ptr<IpcReceiverContext>;
}
namespace ServiceModel { class FabricUpgradeSpecification; }
namespace Reliability
{
    class ActivateMessageBody;
    class DeactivateMessageBody;
    class DeleteReplicaMessageBody;
    class DoReconfigurationMessageBody;
    class FailoverUnitReplyMessageBody;
    class GenerationUpdateMessageBody;
    class GetLSNReplyMessageBody;
    class RAReplicaMessageBody;
    class ReplicaMessageBody;
    class ReplicaReplyMessageBody;
    class ReportLoadMessageBody;
}
namespace Reliability::ReconfigurationAgentComponent
{
    class ClientReportFaultJobItemContext;
    class GenerationUpdateJobItemContext;
    class GetLfumJobItemContext;
    class JobItemContextBase;
    template<typename TBody, typename TEntity> class MessageContext;
    class NodeUpdateServiceJobItemContext;
    class ProxyUpdateServiceDescriptionReplyMessageBody;
    class RAMessage;
    class ReplicaCloseMode;
    class ReplicaUpReplyJobItemContext;
    class ReportFaultMessageBody;
    class TransitionErrorCode;
    namespace Infrastructure
    {
        template<typename T> class EntityPreCommitNotificationSink;
        template<typename T> class LockedEntityPtr;
        using LockedFailoverUnitPtr = LockedEntityPtr<FailoverUnit>;
    }
    namespace MessageRetry { class FMMessageRetryComponent; }
}
using ThreadpoolFactory = std::function<Reliability::ReconfigurationAgentComponent::Infrastructure::IThreadpoolUPtr(
    Reliability::ReconfigurationAgentComponent::ReconfigurationAgent &)>;

#include "Reliability/Failover/common/GenerationHeader.h"
#include "Reliability/Failover/common/RSMessage.h"
#include "Reliability/Failover/common/ServiceTypeNotificationRequestMessageBody.h"
#include "Reliability/Failover/common/NodeUpgradeReplyMessageBody.h"
#include "Reliability/Failover/common/NodeFabricUpgradeReplyMessageBody.h"
#include "Reliability/Failover/common/IMessageMetadata.h"
#include "Reliability/Failover/common/IMessageHandler.h"
#include "Reliability/Failover/IFederationWrapper.h"
#include "IReconfigurationAgent.h"
#include "Storage.KeyValueStoreFactory.h"
#include "ProxyMessageFlags.h"
#include "RAReplicaOpenMode.h"
#include "Communication.MessageTarget.h"
#include "Communication.StalenessCheckType.h"
#include "Communication.MessageMetadata.h"
#include "Communication.MessageMetadataTable.h"
#include "Communication.FMTransport.h"
#include "GenerationState.h"
#include "GenerationStateManager.h"
#include "MessageHandler.h"
#include "ReconfigurationAgent.h"

extern const std::wstring DefaultActivityId;
