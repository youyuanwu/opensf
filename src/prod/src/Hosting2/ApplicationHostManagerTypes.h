#pragma once

#include "Hosting2/HostingSubsystemTypes.h"
#ifndef OPENSF_IMPORT_COMPONENTS
#include "Common/ActivityDescription.h"
#include "Common/ResourceHolder.h"
#endif

namespace Hosting2
{
    class ApplicationHostCodePackageOperationRequest;
    class CodePackageContext;
    class CodePackageEventDescription;
    class CodePackageTerminationNotificationRequest;
    class FinishRegisterApplicationHostRequest;
    class StartRegisterApplicationHostRequest;
    class UnregisterApplicationHostRequest;
}

#include "Hosting2/ApplicationHostManager.h"
