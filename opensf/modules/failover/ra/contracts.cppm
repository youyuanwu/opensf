module;

#include "Common/ComContracts.h"
import opensf.fabricruntime.internal;
#include "Common/AsyncOperationFwd.h"
#include "Common/ComUnknownBase.h"
#include "Common/EnumTrace.h"
#include "Common/Guid.h"
#include "Common/RwLock.h"
#include "Reliability/Failover/FailoverPointers.h"
#include "ServiceModel/ServiceModelPointers.h"

namespace Reliability { class ConsistencyUnitDescription; }

#include "Reliability/Failover/ra/ComProxyReplicator.h"
#include "Reliability/Failover/ra/ComProxyStatefulService.h"
#include "Reliability/Failover/ra/ComProxyStatelessService.h"
#include "Reliability/Failover/ra/AccessStatus.h"
#include "Reliability/Failover/ra/AccessStatusType.h"
#include "Reliability/Failover/ra/ReadWriteStatusValue.h"
#include "Reliability/Failover/ra/ComServicePartitionInfo.h"
#include "Reliability/Failover/ra/ComServicePartitionBase.h"
#include "Reliability/Failover/ra/ComStatelessServicePartition.h"
#include "Reliability/Failover/ra/ComStatefulServicePartition.h"

export module opensf.failover.ra.contracts;

export using ::HRESULT;
export using ::IFabricAsyncOperationCallback;
export using ::IFabricAsyncOperationContext;
export using ::IFabricCodePackageActivationContext;
export using ::IFabricCodePackageActivator;
export using ::IFabricDataLossHandler;
export using ::IFabricGetReplicatorStatusResult;
export using ::IFabricPrimaryReplicator;
export using ::IFabricReplicator;
export using ::IFabricStateProvider;
export using ::IFabricStateProvider2Factory;
export using ::IFabricStateReplicator;
export using ::IFabricStatefulServicePartition;
export using ::IFabricStatefulServiceReplica;
export using ::IFabricStatefulServiceReplicaStatusResult;
export using ::IFabricStatelessServiceInstance;
export using ::IFabricStatelessServicePartition;
export using ::IFabricStringResult;
export using ::IFabricTransactionalReplicatorRuntimeConfigurations;
export using ::IID_IFabricInternalStatefulServiceReplica2;
export using ::IID_IFabricReplicator;
export using ::IID_IFabricStateReplicator;
export using ::IID_IFabricStatefulServicePartition;
export using ::IID_IFabricStatelessServicePartition;

export namespace Reliability::ReconfigurationAgentComponent
{
    using ::Reliability::ReconfigurationAgentComponent::ComProxyReplicator;
    using ::Reliability::ReconfigurationAgentComponent::ComProxyReplicatorUPtr;
    using ::Reliability::ReconfigurationAgentComponent::ComProxyStatefulService;
    using ::Reliability::ReconfigurationAgentComponent::ComProxyStatelessService;
    using ::Reliability::ReconfigurationAgentComponent::ComServicePartitionBase;
    using ::Reliability::ReconfigurationAgentComponent::ComServicePartitionInfo;
    using ::Reliability::ReconfigurationAgentComponent::ComStatefulServicePartition;
    using ::Reliability::ReconfigurationAgentComponent::ComStatelessServicePartition;
}
