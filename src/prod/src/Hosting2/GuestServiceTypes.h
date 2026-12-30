#pragma once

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
