module;

#include <FabricRuntime.h>
#include <FabricRuntime_.h>

export module opensf.servicegroup.contracts;

export using ::FabricGetNodeContext;
export using ::IFabricAsyncOperationCallback;
export using ::IFabricAsyncOperationContext;
export using ::IFabricAtomicGroupStateProvider;
export using ::IFabricAtomicGroupStateReplicator;
export using ::IFabricBatchOperationData;
export using ::IFabricBatchOperationStream;
export using ::IFabricCodePackage;
export using ::IFabricCodePackageActivationContext;
export using ::IFabricCodePackageChangeHandler;
export using ::IFabricConfigurationPackage;
export using ::IFabricConfigurationPackage2;
export using ::IFabricConfigurationPackageChangeHandler;
export using ::IFabricDataPackage;
export using ::IFabricDataPackageChangeHandler;
export using ::IFabricDisposable;
export using ::IFabricInternalBrokeredService;
export using ::IFabricInternalManagedReplicator;
export using ::IFabricInternalStateReplicator;
export using ::IFabricNodeContextResult;
export using ::IFabricNodeContextResult2;
export using ::IFabricOperation;
export using ::IFabricOperationData;
export using ::IFabricOperationDataStream;
export using ::IFabricOperationStream;
export using ::IFabricOperationStream2;
export using ::IFabricReplicator;
export using ::IFabricReplicatorSettingsResult;
export using ::IFabricServiceGroupFactory;
export using ::IFabricServiceGroupFactoryBuilder;
export using ::IFabricServiceGroupPartition;
export using ::IFabricStateProvider;
export using ::IFabricStateReplicator;
export using ::IFabricStateReplicator2;
export using ::IFabricStatefulServiceFactory;
export using ::IFabricStatefulServicePartition;
export using ::IFabricStatefulServicePartition1;
export using ::IFabricStatefulServicePartition2;
export using ::IFabricStatefulServicePartition3;
export using ::IFabricStatefulServiceReplica;
export using ::IFabricStatelessServiceFactory;
export using ::IFabricStatelessServiceInstance;
export using ::IFabricStatelessServicePartition;
export using ::IFabricStatelessServicePartition1;
export using ::IFabricStatelessServicePartition2;
export using ::IFabricStatelessServicePartition3;
export using ::IFabricStringListResult;
export using ::IFabricStringResult;
export using ::IID_IFabricAsyncOperationCallback;
export using ::IID_IFabricAsyncOperationContext;
export using ::IID_IFabricAtomicGroupStateProvider;
export using ::IID_IFabricAtomicGroupStateReplicator;
export using ::IID_IFabricCodePackageActivationContext;
export using ::IID_IFabricConfigurationPackage;
export using ::IID_IFabricConfigurationPackage2;
export using ::IID_IFabricConfigurationPackageChangeHandler;
export using ::IID_IFabricInternalBrokeredService;
export using ::IID_IFabricInternalManagedReplicator;
export using ::IID_IFabricInternalStateReplicator;
export using ::IID_IFabricNodeContextResult;
export using ::IID_IFabricNodeContextResult2;
export using ::IID_IFabricOperation;
export using ::IID_IFabricOperationData;
export using ::IID_IFabricOperationDataStream;
export using ::IID_IFabricOperationStream;
export using ::IID_IFabricOperationStream2;
export using ::IID_IFabricServiceGroupFactory;
export using ::IID_IFabricServiceGroupFactoryBuilder;
export using ::IID_IFabricServiceGroupPartition;
export using ::IID_IFabricStateProvider;
export using ::IID_IFabricStateReplicator;
export using ::IID_IFabricStateReplicator2;
export using ::IID_IFabricStatefulServiceFactory;
export using ::IID_IFabricStatefulServicePartition;
export using ::IID_IFabricStatefulServicePartition1;
export using ::IID_IFabricStatefulServicePartition2;
export using ::IID_IFabricStatefulServicePartition3;
export using ::IID_IFabricStatefulServiceReplica;
export using ::IID_IFabricStatelessServiceFactory;
export using ::IID_IFabricStatelessServiceInstance;
export using ::IID_IFabricStatelessServicePartition;
export using ::IID_IFabricStatelessServicePartition1;
export using ::IID_IFabricStatelessServicePartition2;
export using ::IID_IFabricStatelessServicePartition3;
export using ::IID_IFabricStringResult;

export namespace ServiceGroup
{
    inline constexpr FABRIC_ATOMIC_GROUP_ID InvalidAtomicGroupId = FABRIC_INVALID_ATOMIC_GROUP_ID;
    inline constexpr FABRIC_SEQUENCE_NUMBER InvalidSequenceNumber = FABRIC_INVALID_SEQUENCE_NUMBER;
}
