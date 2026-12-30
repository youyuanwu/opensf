#pragma once

#include "Common/ErrorCode.h"
import opensf.common.com;
#include "Common/ComponentRoot.h"
#include "Common/Event.h"
#include "Common/FabricNodeConfig.h"
#include "Common/PerformanceCounterSet.h"
#include "Common/PerformanceProviderDefinition.h"
#include "Common/Stopwatch.h"
#include "Common/SystemHealthReportCode.h"
#include "Common/TextTraceWriter.h"
#include "Common/TimeoutHelper.h"
#include "Federation/FederationPointers.h"
#include "Transport/MessageTypes.h"
#include "api/definitions/InterfacePointers.h"
#include "client/ClientPointers.h"
#include "ServiceModel/ApplicationIdentifier.h"
#include "ServiceModel/federation/NodeInstance.h"
#include "ServiceModel/reliability/failover/GenerationNumber.h"
#include "ServiceModel/reliability/failover/Epoch.h"
#include "ServiceModel/reliability/failover/ServiceTypeUpdateKind.h"
#include "Reliability/Failover/FailoverPointers.h"
#include "Reliability/LoadBalancing/IFailoverManager.h"

struct IFabricStatefulServicePartition;

namespace ServiceModel
{
    class AttributeList;
    class HealthReport;
    class ServiceTypeIdentifier;
}
namespace Reliability
{
    class NodeUpMessageBody;
    class ServicePackageInfo;
    class ServiceTypeInfo;
    namespace FailoverManagerComponent
    {
        class FTEventSource;
        class MessageEventSource;
        class NodeEventSource;
        class ServiceEventSource;
    }
}

#include "FailoverThrottle.h"
#include "HealthReportFactory.h"
#include "PerformanceCounters.h"
#include "IFailoverManager.h"
#include "FailoverManager.h"
