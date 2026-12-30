#pragma once

#include "Hosting2/HostingPointers.h"

namespace Reliability { class ServiceDescription; }
namespace Transport { class IpcServer; }
namespace ServiceModel
{
    class ApplicationUpgradeSpecification;
    class FabricUpgradeSpecification;
    class ServicePackageActivationContext;
    class ServiceTypeIdentifier;
    class VersionedServiceTypeIdentifier;
}
namespace Hosting2
{
    class ApplicationDownloadSpecification;
    class ApplicationHostClosedEventArgs;
    class RuntimeClosedEventArgs;
    class SendAvailableContainerImagesEventArgs;
    class ServiceTypeRegistrationEventArgs;
    class ServiceTypeStatusEventArgs;
}

#include "Hosting2/HostingEvents.h"
#include "Hosting2/IHostingSubsystem.h"
