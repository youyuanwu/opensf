#pragma once

#include "ServiceMessageTypes.h"
#ifdef OPENSF_IMPORT_COMPONENTS
import opensf.servicemodel.management;
#else
#include "Common/XmlWriter.h"
#include "ServiceModel/ServiceTypeHealthPolicy.h"
#include "ServiceModel/ApplicationHealthPolicy.h"
#include "ServiceModel/ApplicationHealthPolicyMap.h"
#endif
#include "ServiceModel/SystemServiceMessageBody.h"
#include "SystemServiceTcpMessageBase.h"
#include "ServiceModel/management/InfrastructureService/ReportTaskMessageBody.h"
#include "ServiceModel/management/InfrastructureService/RunCommandMessageBody.h"
#ifndef OPENSF_IMPORT_COMPONENTS
#include "ServiceModel/management/UpgradeOrchestrationService/StartUpgradeDescription.h"
#endif
#include "ServiceModel/management/UpgradeOrchestrationService/StartUpgradeMessageBody.h"
#include "ServiceModel/management/UpgradeOrchestrationService/GetClusterConfigurationMessageBody.h"
#ifndef OPENSF_IMPORT_COMPONENTS
#include "ServiceModel/management/ResourceManager/ResourceIdentifier.h"
#endif
#include "ServiceModel/management/ResourceManager/ResourceTypes.h"
#include "ServiceModel/management/GatewayResourceManager/CreateGatewayResourceMessageBody.h"
#include "ServiceModel/management/GatewayResourceManager/DeleteGatewayResourceMessageBody.h"
#include "CentralSecretServiceMessage.h"
#include "ResourceManagerMessage.h"
#include "GatewayResourceManagerTcpMessage.h"
#include "InfrastructureServiceTcpMessage.h"
#include "UpgradeOrchestrationServiceTcpMessage.h"
