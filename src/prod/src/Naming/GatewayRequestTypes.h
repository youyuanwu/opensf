#pragma once

#include "MessageTypes.h"
#include "GatewayTypes.h"
#include "Common/TimedAsyncOperation.h"
#include "Common/Timer.h"
#include "Common/VersionRangeCollection.h"
#include "Common/TraceEventWriter.h"
#include "systemservices/SystemServiceFilterHeader.h"
#include "systemservices/SystemServiceLocation.h"
#include "Constants.h"

namespace Naming { using Common::StringWriter; }
namespace SystemServices { class ServiceRoutingAgentHeader; }

#include "ActivityTracedComponent.h"
#include "GatewayEventSource.h"
#include "NamingUtility.h"
#include "EntreeService.RequestAsyncOperationBase.h"
