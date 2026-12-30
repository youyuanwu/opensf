#pragma once

#include "Common/FabricNodeConfig.h"
#include "Common/ProcessTerminationService.h"
#include "Common/Random.h"
#include "Common/RootedObjectPointer.h"
#include "Common/TraceEventContext.h"
#include "Hosting2/HostingPointerTypes.h"
#include "Hosting2/Hosting.RuntimePointers.h"
#include "Store/StorePointers.h"
#include "ktllogger/KtlLoggerPointers.h"
#include "client/ClientPointers.h"
#include "api/definitions/InterfacePointers.h"
#include "ResolverTypes.h"
#include "ServiceModel/reliability/failover/FailoverUnitIdTypes.h"
#include "ServiceModel/reliability/failover/PartitionId.h"
#include "common/GenerationHeader.h"
#include "common/NodeDescription.h"
#include "common/SendReceiveToFMOperation.h"
#include "ServiceModel/reliability/failover/NodeDeactivationIntent.h"
#include "ServiceModel/reliability/failover/NodeDeactivationStatus.h"

namespace Api { class ComStatefulServiceFactory; }
namespace Hosting2
{
    class ApplicationHostClosedEventArgs;
    class RuntimeClosedEventArgs;
    class SendAvailableContainerImagesEventArgs;
    class ServiceTypeRegistrationEventArgs;
    class ServiceTypeStatusEventArgs;
}
namespace Naming { class ServiceUpdateDescription; }
namespace Query
{
    class QueryAddressHeader;
    class QueryRequestMessageBodyInternal;
}
namespace Reliability
{
    class CreateServiceReplyMessageBody;
    class FailoverUnitInfo;
    class NodeProgress;
    class ServicePackageInfo;
    class ServiceDescriptionReplyMessageBody;
    class UpdateServiceReplyMessageBody;
}
namespace ServiceModel
{
    class DeleteNetworkDescription;
    namespace ModelV2 { class NetworkResourceDescription; }
}
namespace Transport { class IpcServer; }

#include "IReliabilitySubsystem.h"
#include "common/NodeUpOperationFactory.h"
#include "ChangeNotificationOperation.h"
#include "ServiceAdminClient.h"
#include "ReliabilitySubsystem.h"
