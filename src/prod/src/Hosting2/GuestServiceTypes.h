#pragma once

#ifndef OPENSF_IMPORT_COMPONENTS
#include "ServiceModel/PublicFabricTypes.h"
#include <FabricRuntime.h>
#include "Common/Atomics.h"
#include "Common/ComPointer.h"
#include "Common/ComUnknownBase.h"
#include "Common/ErrorCode.h"
#include "Common/Guid.h"
#include "Common/TextTraceComponent.h"
#endif

namespace ServiceModel { struct EndpointDescription; }
namespace Hosting2
{
    class ApplicationHostContext;
    class CodePackageContext;
    class CodePackageEventDescription;
    class ComGuestServiceCodePackageActivationManager;
}

#include "Hosting2/IGuestServiceTypeHost.h"
#include "Hosting2/IGuestServiceInstance.h"
#include "Hosting2/IGuestServiceReplica.h"
