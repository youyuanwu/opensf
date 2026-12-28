#pragma once

#ifndef OPENSF_IMPORT_COMPONENTS
#include "Common/AsyncFabricComponent.h"
#include "Common/Event.h"
#include "Common/FabricNodeConfig.h"
#include "Federation/FederationPointers.h"
#include "Transport/TransportFwd.h"
#include "api/definitions/InterfacePointers.h"
#include "client/ClientPointers.h"
#include "ktllogger/KtlLoggerPointers.h"
#endif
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
