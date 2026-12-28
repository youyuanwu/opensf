#pragma once

#include "Hosting2/HostContextTypes.h"
#include "Hosting2/ApplicationHostManagerTypes.h"
#ifndef OPENSF_IMPORT_COMPONENTS
#include "Common/FileChangeMonitor.h"
#include "Common/Random.h"
#include "Common/StateMachine.h"
#include "Common/SystemHealthReportCode.h"
#include "ServiceModel/ManifestTypes.h"
#include "ServiceModel/EntryPointStatus.h"
#include "ServiceModel/CodePackageEntryPointStatistics.h"
#include "ServiceModel/CodePackageEntryPoint.h"
#endif
#include "Hosting2/CodePackageActivationId.h"
#include "Hosting2/CodePackageRuntimeInformation.h"
#include "Hosting2/GuestServiceTypeInfo.h"
#include "Hosting2/ServicePackageEnvironmentContext.h"

namespace ServiceModel { class DeployedCodePackageQueryResult; }

#include "Hosting2/CodePackage.h"
#include "Hosting2/CodePackageInstance.h"
