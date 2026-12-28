#pragma once

#ifndef OPENSF_IMPORT_COMPONENTS
#include "ServiceModel/InternalFabricTypes.h"
#include <FabricRuntime.h>
#include "Common/ComPointer.h"
#include "Common/ComUnknownBase.h"
#include "Common/ComponentRoot.h"
#include "Common/ConfigSettings.h"
#include "Common/TextTraceComponent.h"
#include "Management/ImageModel/RunLayoutSpecification.h"
#include "ServiceModel/ManifestTypes.h"
#include "ServiceModel/HealthReportSendOptions.h"
#include "ServiceModel/hosting2/CodePackageInstanceIdentifier.h"
#include "client/ClientPointers.h"
#endif
#include "Hosting2/HostingPointers.h"
#include "Hosting2/Hosting.RuntimePointers.h"
#include "Hosting2/FabricNodeContext.h"
#include "Hosting2/ITentativeCodePackageActivationContext.h"
#include "Hosting2/PackageChangeHandler.h"

namespace ServiceModel { class HealthInformation; }

#include "Hosting2/CodePackageActivationContext.h"
