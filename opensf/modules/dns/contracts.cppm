module;

#include <FabricClient_.h>
#include <FabricRuntime.h>

export module opensf.dns.contracts;

export using ::FabricCreateLocalClient;
export using ::FabricCreateLocalClient2;
export using ::FabricCreateRuntime;
export using ::FabricGetNodeContext;
export using ::IFabricAsyncOperationCallback;
export using ::IFabricAsyncOperationContext;
export using ::IFabricNodeContextResult2;
export using ::IFabricPropertyManagementClient;
export using ::IFabricPropertyValueResult;
export using ::IFabricResolvedServicePartitionResult;
export using ::IFabricRuntime;
export using ::IFabricServiceDescriptionResult;
export using ::IFabricServiceManagementClient;
export using ::IFabricServiceManagementClient4;
export using ::IFabricServiceNotification;
export using ::IFabricServiceNotificationEventHandler;
export using ::IFabricStatelessServiceFactory;
export using ::IFabricStatelessServiceInstance;
export using ::IFabricStatelessServicePartition;
export using ::IFabricStatelessServicePartition2;
export using ::IFabricStringResult;
export using ::IInternalFabricServiceManagementClient2;
export using ::IID_IFabricAsyncOperationCallback;
export using ::IID_IFabricAsyncOperationContext;
export using ::IID_IFabricPropertyManagementClient;
export using ::IID_IFabricRuntime;
export using ::IID_IFabricServiceManagementClient4;
export using ::IID_IFabricServiceNotificationEventHandler;
export using ::IID_IFabricStatelessServiceFactory;
export using ::IID_IFabricStatelessServiceInstance;
export using ::IID_IFabricStatelessServicePartition2;
export using ::IID_IFabricStringResult;
export using ::IID_IInternalFabricServiceManagementClient2;

export namespace opensf::dns
{
    inline constexpr auto health_report_infinite_ttl = FABRIC_HEALTH_REPORT_INFINITE_TTL;
    inline constexpr auto auto_sequence_number = FABRIC_AUTO_SEQUENCE_NUMBER;
}
