#pragma once

#ifndef OPENSF_IMPORT_COMPONENTS
#include "ServiceModel/PublicFabricTypes.h"
#include "Common/ActivityId.h"
#include "Common/TimeSpan.h"
#endif
#include "Transport/Message.h"
#ifndef OPENSF_IMPORT_COMPONENTS
#include "ServiceModel/transport/SecurityProvider.h"
#endif
#include "Transport/FabricActivityHeader.h"
#include "Transport/TimeoutHeader.h"
#include "Transport/ForwardMessageHeader.h"
#include "Transport/IdempotentHeader.h"
#include "Transport/IpcHeader.h"
#include "Transport/RequestInstanceHeader.h"
#include "Transport/ClientAuthHeader.h"
