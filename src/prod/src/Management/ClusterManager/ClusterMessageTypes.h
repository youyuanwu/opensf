#pragma once

#include <windows.h>
#include "ResourceMacros.h"
#include "Common/TraceEventWriter.h"
#include "Common/TimedAsyncOperation.h"
#include "Common/PerformanceCounterSet.h"
#include "Common/PerformanceProviderDefinition.h"
#include "ServiceModel/ReplicationConfigTypes.h"
#include "ServiceModel/QueryTypes.h"
#include "ServiceModel/QueryResultTypes.h"
#include "client/ClientServerTransport/ClusterMessageTypes.h"
#include "Store/StoreDataTypes.h"
#include "Management/Common/ManagementConfig.h"
#include "systemservices/SystemServiceFilterHeader.h"
#include "systemservices/SystemServiceLocation.h"
#include "Constants.h"
#include "ApplicationDescription.h"
#include "CreateApplicationServiceFromTemplateMessageBody.h"
#include "CreateApplicationServiceMessageBody.h"
#include "ClusterManagerMessage.h"
#include "RolloutManagerState.h"

namespace Management::ClusterManager { using Common::ExtendedEventMetadata; }

#include "ClusterManagerEventSource.h"
#include "ClusterManagerCounters.h"
