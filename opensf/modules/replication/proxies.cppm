module;

#include "Common/ComContracts.h"
import opensf.fabricruntime;
#include "Common/AsyncOperationFwd.h"
#include "Common/ComPointer.h"

namespace Common { class ErrorCode; }

#include "Reliability/Replication/ComProxyAsyncEnumOperation.h"
#include "Reliability/Replication/ComProxyStateProvider.h"
#include "Reliability/Replication/ComProxyStatefulServicePartition.h"

export module opensf.replication.proxies;

export using ::IFabricAsyncOperationCallback;
export using ::IFabricAsyncOperationContext;
export using ::IFabricOperation;
export using ::IFabricOperationData;
export using ::IFabricOperationDataStream;
export using ::IFabricReplicator;
export using ::IFabricStateProvider;
export using ::IFabricStateReplicator;
export using ::IFabricStatefulServicePartition;
export using ::IID_IFabricAsyncOperationCallback;
export using ::IID_IFabricAsyncOperationContext;
export using ::IID_IFabricOperationData;
export using ::IID_IFabricOperationDataStream;
export using ::IID_IFabricStateProvider;
export using ::IID_IFabricStatefulServicePartition;

export namespace Common
{
    using ::Common::ComPointer;
}

export namespace Reliability::ReplicationComponent
{
    using ::Reliability::ReplicationComponent::ComProxyAsyncEnumOperationData;
    using ::Reliability::ReplicationComponent::ComProxyStateProvider;
    using ::Reliability::ReplicationComponent::ComProxyStatefulServicePartition;
}
