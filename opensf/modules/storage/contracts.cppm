module;

#include <FabricRuntime_.h>

export module opensf.storage.contracts;
export import opensf.storage.operations;

export using ::IFabricBatchOperationData;
export using ::IFabricBatchOperationStream;
export using ::IFabricDataLossHandler;
export using ::IFabricDisposable;
export using ::IFabricGetReplicatorStatusResult;
export using ::IFabricInternalReplicator;
export using ::IFabricInternalStateReplicator;
export using ::IFabricInternalStatefulServicePartition;
export using ::IFabricStateProvider2Factory;
export using ::IFabricStateProviderSupportsCopyUntilLatestLsn;
export using ::IFabricTransactionalReplicator;
export using ::IFabricTransactionalReplicatorRuntimeConfigurations;
export using ::IID_IFabricDataLossHandler;
export using ::IID_IFabricDisposable;
export using ::IID_IFabricInternalReplicator;
export using ::IID_IFabricInternalStateReplicator;
export using ::IID_IFabricInternalStatefulServicePartition;
export using ::IID_IFabricStateProvider2Factory;
export using ::IID_IFabricStateProviderSupportsCopyUntilLatestLsn;
export using ::IID_IFabricTransactionalReplicator;
export using ::IID_IFabricTransactionalReplicatorRuntimeConfigurations;
