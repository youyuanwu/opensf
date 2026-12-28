#pragma once

#ifndef OPENSF_IMPORT_COMPONENTS
#include "Common/Atomics.h"
#include "Common/Path.h"
#include "Common/RootedObjectHolderT.h"
#include "Federation/SiteNodeTypes.h"
#include "Federation/SerializableWithActivation.h"
#include "Federation/GlobalStoreProvider.h"
#include "Federation/FederationSubsystem.h"
#include "Transport/IpcTypes.h"
#include "Management/ImageModel/RunLayoutSpecification.h"
#include "Management/ImageModel/StoreLayoutSpecification.h"
#endif
#include "Hosting2/HostingInterfaceTypes.h"

namespace ServiceModel { class ServicePackageIdentifier; }

#include "Hosting2/HostingSubsystem.h"
