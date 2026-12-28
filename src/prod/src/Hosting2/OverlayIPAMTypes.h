#pragma once

#ifndef OPENSF_IMPORT_COMPONENTS
#include "ServiceModel/InternalFabricTypes.h"
#endif
#include <deque>
#include <unordered_set>
#ifndef OPENSF_IMPORT_COMPONENTS
#include "Common/AsyncOperation.h"
#include "Common/ComponentConfig.h"
#include "Common/ComponentRoot.h"
#include "Common/DateTime.h"
#include "Common/FabricComponent.h"
#include "Common/FormatHandler.h"
#include "Common/Path.h"
#include "Common/RootedObject.h"
#include "Common/RwLock.h"
#include "Common/ScopedHeap.h"
#include "Common/TextTraceComponent.h"
#include "Common/TimeoutHelper.h"
#include "Common/Timer.h"
#include "Common/VariableArgument.h"
#endif
#include "Hosting2/HostingPointers.h"
#include "Hosting2/HostingConfig.h"
#include "Hosting2/OverlayNetworkResource.h"
#include "Hosting2/OverlayNetworkReservationManager.h"
#include "Hosting2/IOverlayIPAM.h"
#include "Hosting2/OverlayIPAM.h"
