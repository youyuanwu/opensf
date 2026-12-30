module;

#include "Common/ComContracts.h"
import opensf.fabricruntime.internal;
#include "Common/ComAsyncOperationContext.h"
#include "Common/ComCompletedAsyncOperationContext.h"
#include "Common/ComStringResult.h"
#include "Common/Guid.h"
#include "Reliability/Replication/ReplicationPointers.h"
#include "Reliability/Replication/IOperationDataFactory.h"
#include "Reliability/Replication/ComReplicator.h"
#include "Reliability/Replication/ComReplicator.BaseOperation.h"
#include "Reliability/Replication/ComOperationStream.h"

export module opensf.replication.contracts;

export using ::IFabricBatchOperation;
export using ::IFabricBatchOperationData;
export using ::IFabricBatchOperationStream;
export using ::IFabricDisposable;
export using ::IFabricGetReplicatorStatusResult;
export using ::IFabricInternalStateReplicator;
export using ::IFabricOperationStream;
export using ::IFabricPrimaryReplicator;
export using ::IFabricReplicatorSettingsResult;
export using ::IFabricStateProviderSupportsCopyUntilLatestLsn;
export using ::IFabricStateReplicator2;
export using ::IFabricStringResult;
export using ::IID_IFabricGetReplicatorStatusResult;
export using ::IID_IFabricInternalStateReplicator;
export using ::IID_IFabricPrimaryReplicator;
export using ::IID_IFabricReplicator;
export using ::IID_IFabricReplicatorSettingsResult;
export using ::IID_IFabricStateProviderSupportsCopyUntilLatestLsn;
export using ::IID_IFabricStateReplicator;
export using ::IID_IFabricStateReplicator2;

export namespace Common
{
    using ::Common::ComAsyncOperationContext;
    using ::Common::ComAsyncOperationContextCPtr;
    using ::Common::ComCompletedAsyncOperationContext;
    using ::Common::ComStringResult;
}

export namespace Reliability::ReplicationComponent
{
    using ::Reliability::ReplicationComponent::ComOperationStream;
    using ::Reliability::ReplicationComponent::ComReplicator;
}
