#pragma once

#include "NotificationTypes.h"
#include "Common/JobQueue.h"
#include "Common/PerformanceCounterSet.h"
#include "Common/PerformanceProviderDefinition.h"
#include "Common/SecurityConfig.h"
#include "ServiceModel/Claim.h"
#include "ServiceModel/ReplicationConfigTypes.h"
#include "Transport/IpcTypes.h"
#include "api/definitions/InterfacePointers.h"
#include "api/definitions/IClaimsAuthenticator.h"
#include "client/HealthReportingTransport.h"
#include "client/ClientServerTransport/ClientProtocolVersionHeader.h"
#include "systemservices/ServiceRoutingAgentHeader.h"
#include "Constants.h"
#include "NamingConfig.h"
#include "GatewayCounters.h"
#include "ProxyToEntreeServiceIpcChannel.h"
#include "ServiceNotificationManagerProxy.h"

namespace Naming
{
    using Common::StringWriter;
    class FileTransferGateway;
    using FileTransferGatewayUPtr = std::unique_ptr<FileTransferGateway>;
}

#include "ActivityTracedComponent.h"
#include "EntreeServiceProxy.h"
#include "EntreeServiceProxy.RequestAsyncOperationBase.h"
