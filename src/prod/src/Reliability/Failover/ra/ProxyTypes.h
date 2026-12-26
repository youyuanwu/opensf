#pragma once

#include <FabricRuntime.h>
#include <FabricRuntime_.h>
#include "Common/ActivityDescription.h"
#include "Common/AsyncFabricComponent.h"
#include "Common/ComUnknownBase.h"
#include "Common/ComponentRoot.h"
#include "Common/RootedObject.h"
#include "Common/Stopwatch.h"
#include "Common/SystemHealthReportCode.h"
#include "Common/Timer.h"
#include "Common/TraceCorrelatedEvent.h"
#include "Federation/FederationPointers.h"
#include "Reliability/Failover/common/FailoverConfigTypes.h"
#include "Reliability/Failover/common/ReplicaTypes.h"
#include "Reliability/Replication/IReplicatorHealthClient.h"
#include "ServiceModel/HealthReportSendOptions.h"
#include "ServiceModel/ServiceModelPointers.h"
#include "ServiceModel/SystemServiceApplicationNameHelper.h"
#include "ServiceModel/reliability/failover/FaultType.h"
#include "Transport/MessageTypes.h"
#include "client/ClientPointers.h"
#include "data/txnreplicator/TransactionalReplicatorPointers.h"
#include "Hosting2/IApplicationHost.h"
#include "OperationManagerTypes.h"

namespace Common { template<typename T, typename R> class JobQueue; }
namespace Transport
{
    class IpcClient;
    class IpcReceiverContext;
    using IpcReceiverContextUPtr = std::unique_ptr<IpcReceiverContext>;
}
namespace ServiceModel
{
    class DeployedServiceReplicaDetailQueryResult;
    class HealthReport;
    class LoadMetricReport;
}
namespace Reliability
{
    template<typename R> class MessageProcessingJobItem;
    namespace ReplicationComponent { class IReplicatorFactory; }
    namespace LoadBalancingComponent { class LoadMetric; }
    namespace ReconfigurationAgentComponent
    {
        template<class T> class FailoverUnitProxyContext;
        class ProxyRequestMessageBody;
    }
}

#include "Reliability/Failover/common/IMessageMetadata.h"
#include "Reliability/Failover/common/IMessageHandler.h"
#include "ProxyId.h"
#include "IReconfigurationAgentProxy.h"
#include "ReconfigurationAgentProxy.h"
#include "ComProxyReplicator.h"
#include "ComProxyStatefulService.h"
#include "ComProxyStatelessService.h"
#include "AccessStatus.h"
#include "AccessStatusType.h"
#include "ReadWriteStatusValue.h"
#include "ReadWriteStatusState.h"
#include "ComServicePartitionInfo.h"
#include "ComServicePartitionBase.h"
#include "ComStatelessServicePartition.h"
#include "ComStatefulServicePartition.h"
#include "CatchupType.h"
#include "CatchupResult.h"
#include "UpdateConfigurationReason.h"
#include "ProxyErrorCode.h"
#include "ProxyMessageStage.h"
#include "ProxyActions.h"
#include "ProxyActionsListTypes.h"
#include "ProxyActionsList.h"
#include "ProxyConfigurationStage.h"
#include "ReplicaStates.h"
#include "ReplicaOpenMode.h"
#include "ReplicaProxyStates.h"
#include "ReplicaProxy.h"
#include "ReplicatorStates.h"
#include "FailoverUnitProxyStates.h"
#include "FailoverUnitProxyLifeCycleState.h"
#include "LockedFailoverUnitProxyPtr.h"
#include "FailoverUnitProxy.ConfigurationUtility.h"
#include "FailoverUnitProxy.h"
#include "ProxyOutgoingMessage.h"
