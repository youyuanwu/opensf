#pragma once

#ifdef OPENSF_IMPORT_FABRIC_TYPES
#include "Common/ComContracts.h"
import opensf.fabricclient.internal;
#else
#include <FabricClient_.h>
#endif
#include <map>
#include "Common/ComUnknownBase.h"
#include "Common/RwLock.h"
#include "api/definitions/InterfacePointers.h"
#include "api/definitions/IFabricTestClient.h"
#include "api/wrappers/ComFabricClient.h"
