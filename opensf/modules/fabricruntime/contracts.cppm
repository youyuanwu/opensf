module;

#include "ServiceModel/InternalFabricTypes.h"
#include <FabricCommon_.h>
#include "FabricRuntime.h"
#include "FabricRuntime_.h"
#include "ServiceGroup/Service/ServiceGroup.InternalPublic.h"
#include "FabricContainerActivatorService_.h"
#include <FabricServiceCommunication_.h>
#include <FabricTransport_.h>

export module opensf.fabricruntime.contracts;

export using ::BOOLEAN;
export using ::DWORD;
export using ::LONG;
export using ::LONGLONG;
export using ::LPCWSTR;
export using ::ULONG;
export using ::ULONGLONG;

export using ::COMMUNICATION_CLIENT_ID;
export using ::FABRIC_MESSAGE_BUFFER;
export using ::FABRIC_SERVICE_LISTENER_ADDRESS;
export using ::FABRIC_SERVICE_TRANSPORT_SETTINGS;
export using ::FABRIC_SERVICE_TRANSPORT_SETTINGS_EX1;
export using ::FABRIC_TRANSPORT_LISTEN_ADDRESS;
export using ::FABRIC_TRANSPORT_MESSAGE_BUFFER;
export using ::FABRIC_TRANSPORT_SETTINGS;
export using ::IFabricClientConnection;
export using ::IFabricCommunicationMessageHandler;
export using ::IFabricCommunicationMessageSender;
export using ::IFabricServiceCommunicationClient;
export using ::IFabricServiceCommunicationClient2;
export using ::IFabricServiceCommunicationListener;
export using ::IFabricServiceCommunicationMessage;
export using ::IFabricServiceConnectionEventHandler;
export using ::IFabricServiceConnectionHandler;
export using ::IFabricTransportCallbackMessageHandler;
export using ::IFabricTransportClient;
export using ::IFabricTransportClientConnection;
export using ::IFabricTransportClientEventHandler;
export using ::IFabricTransportConnectionHandler;
export using ::IFabricTransportListener;
export using ::IFabricTransportMessage;
export using ::IFabricTransportMessageDisposer;
export using ::IFabricTransportMessageHandler;
export using ::IID_IFabricAsyncOperationCallback;
export using ::IID_IFabricClientConnection;
export using ::IID_IFabricCommunicationMessageHandler;
export using ::IID_IFabricCommunicationMessageSender;
export using ::IID_IFabricServiceCommunicationClient;
export using ::IID_IFabricServiceCommunicationClient2;
export using ::IID_IFabricServiceCommunicationListener;
export using ::IID_IFabricServiceCommunicationMessage;
export using ::IID_IFabricServiceConnectionEventHandler;
export using ::IID_IFabricServiceConnectionHandler;
export using ::IID_IFabricTransportCallbackMessageHandler;
export using ::IID_IFabricTransportClient;
export using ::IID_IFabricTransportClientConnection;
export using ::IID_IFabricTransportClientEventHandler;
export using ::IID_IFabricTransportConnectionHandler;
export using ::IID_IFabricTransportListener;
export using ::IID_IFabricTransportMessage;
export using ::IID_IFabricTransportMessageDisposer;
export using ::IID_IFabricTransportMessageHandler;

export using ::CreateServiceGroupFactoryBuilder;
export using ::FabricLoadSecurityCredentials;
export using ::FabricSetThreadTestLimit;
export using ::IFabricAsyncOperationCallback;
export using ::IFabricAsyncOperationContext;
export using ::IFabricCodePackage;
export using ::IFabricCodePackage2;
export using ::IFabricCodePackageActivationContext;
export using ::IFabricCodePackageActivationContext2;
export using ::IFabricCodePackageActivationContext3;
export using ::IFabricCodePackageActivationContext4;
export using ::IFabricCodePackageActivationContext5;
export using ::IFabricCodePackageActivationContext6;
export using ::IFabricCodePackageActivator;
export using ::IFabricCodePackageChangeHandler;
export using ::IFabricCodePackageEventHandler;
export using ::IFabricCodePackageHost;
export using ::IFabricConfigurationPackage;
export using ::IFabricConfigurationPackage2;
export using ::IFabricConfigurationPackageChangeHandler;
export using ::IFabricDataPackage;
export using ::IFabricDataPackageChangeHandler;
export using ::IFabricHostingSettingsResult;
export using ::IFabricNodeContextResult;
export using ::IFabricNodeContextResult2;
export using ::IFabricPrimaryReplicator;
export using ::IFabricProcessExitHandler;
export using ::IFabricReplicator;
export using ::IFabricRuntime;
export using ::IFabricSecurityCredentialsResult;
export using ::IFabricServiceGroupFactory;
export using ::IFabricServiceGroupFactoryBuilder;
export using ::IFabricStatefulServiceFactory;
export using ::IFabricStatefulServicePartition;
export using ::IFabricStatefulServicePartition2;
export using ::IFabricStatefulServiceReplica;
export using ::IFabricStatelessServiceFactory;
export using ::IFabricStatelessServiceInstance;
export using ::IFabricStatelessServicePartition;
export using ::IFabricStatelessServicePartition2;
export using ::IFabricStringListResult;
export using ::IFabricStringResult;
export using ::IID_IFabricAsyncOperationContext;
export using ::IID_IFabricCodePackage;
export using ::IID_IFabricCodePackage2;
export using ::IID_IFabricCodePackageActivationContext;
export using ::IID_IFabricCodePackageActivationContext2;
export using ::IID_IFabricCodePackageActivationContext3;
export using ::IID_IFabricCodePackageActivationContext4;
export using ::IID_IFabricCodePackageActivationContext5;
export using ::IID_IFabricCodePackageActivationContext6;
export using ::IID_IFabricCodePackageActivator;
export using ::IID_IFabricCodePackageChangeHandler;
export using ::IID_IFabricCodePackageEventHandler;
export using ::IID_IFabricCodePackageHost;
export using ::IID_IFabricConfigurationPackage;
export using ::IID_IFabricConfigurationPackage2;
export using ::IID_IFabricDataPackage;
export using ::IID_IFabricHostingSettingsResult;
export using ::IID_IFabricNodeContextResult;
export using ::IID_IFabricNodeContextResult2;
export using ::IID_IFabricPrimaryReplicator;
export using ::IID_IFabricReplicator;
export using ::IID_IFabricRuntime;
export using ::IID_IFabricStatefulServiceFactory;
export using ::IID_IFabricStatefulServiceReplica;
export using ::IID_IFabricStatelessServiceFactory;
export using ::IID_IFabricStatelessServiceInstance;

export namespace opensf::abi
{
    inline constexpr auto NoInterface = E_NOINTERFACE;
    inline const auto StatelessGroupFactoryId = IID_InternalStatelessServiceGroupFactory;
    inline const auto StatefulGroupFactoryId = IID_InternalIStatefulServiceGroupFactory;
}
