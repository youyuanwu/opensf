#pragma once

#ifndef OPENSF_IMPORT_COMPONENTS
#include "ServiceModel/InternalFabricTypes.h"
#ifdef OPENSF_IMPORT_FABRIC_TYPES
#include "Common/ComContracts.h"
import opensf.fabricruntime;
#else
#include <FabricRuntime.h>
#endif
#include "Common/ComponentConfig.h"
#include "Common/Path.h"
#include "ServiceModel/hosting2/HostingTypes.h"
#endif
#include "Hosting2/HostingPointers.h"
#include "Hosting2/Hosting.RuntimePointers.h"
#include "Hosting2/ApplicationHostType.h"
#include "Hosting2/ApplicationHostContext.h"
#include "Hosting2/CodePackageContext.h"
#include "Hosting2/HostingConfig.h"
