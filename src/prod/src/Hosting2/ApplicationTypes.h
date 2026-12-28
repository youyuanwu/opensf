#pragma once

#include "Hosting2/HostContextTypes.h"
#ifndef OPENSF_IMPORT_COMPONENTS
#include "Common/RootedObjectHolderT.h"
#include "Common/StateMachine.h"
#include "Management/ImageModel/RunLayoutSpecification.h"
#include "ServiceModel/ManifestTypes.h"
#include "ServiceModel/UpgradeType.h"
#endif
#include "Hosting2/ServicePackageOperation.h"
#include "Hosting2/ServicePackageInstanceOperation.h"

namespace ServiceModel
{
    class ApplicationUpgradeSpecification;
    class DeployedApplicationQueryResult;
}

#include "Hosting2/Application.h"
