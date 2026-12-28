#pragma once

#ifdef OPENSF_IMPORT_COMPONENTS
import opensf.servicemodel.naming;
#else
#include "Common/Global.h"
#include "Common/ScopedHeap.h"
#include "ServiceModel/InternalFabricTypes.h"
#include "ServiceModel/Constants.h"
#include "ServiceModel/ClientServerMessageBody.h"
#include "ServiceModel/ServiceTypeIdentifier.h"
#include "ServiceModel/SystemServiceApplicationNameHelper.h"
#endif
#include "Transport/MessageTypes.h"
#include "ClientServerRequestMessage.h"
#include "systemservices/IpcFailureBody.h"
#include "systemservices/ServiceRoutingAgentHeader.h"
#include "systemservices/ServiceRoutingAgentMessage.h"
