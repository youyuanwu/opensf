module;

#include <FabricRuntime.h>
#include "Common/AsyncOperationFwd.h"
#include "Common/ComPointer.h"

namespace Common { class ErrorCode; }

#include "Reliability/Replication/ComProxyAsyncEnumOperation.h"
#include "Reliability/Replication/ComProxyStateProvider.h"
#include "Reliability/Replication/ComProxyStatefulServicePartition.h"

export module opensf.replication.proxies;

export using ::IFabricOperation;
export using ::IFabricOperationData;
export using ::IFabricOperationDataStream;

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
