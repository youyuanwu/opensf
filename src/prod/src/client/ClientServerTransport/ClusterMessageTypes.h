#pragma once

#include "ServiceMessageTypes.h"
#include "Common/MoveUPtr.h"
#ifdef OPENSF_IMPORT_COMPONENTS
import opensf.servicemodel.upgrades;
import opensf.servicemodel.manifest;
import opensf.servicemodel.modelv2;
#else
#include "ServiceModel/UpgradeTypes.h"
#include "ServiceModel/DeleteApplicationDescription.h"
#include "ServiceModel/DeleteSingleInstanceDeploymentDescription.h"
#include "ServiceModel/modelV2/ModelV2Types.h"
#include "ServiceModel/naming/NamingTypes.h"
#endif
#include "NamingUriMessageBody.h"
#include "CreateApplicationMessageBody.h"
#include "CreateApplicationResourceMessageBody.h"
#include "UpdateApplicationMessageBody.h"
#include "CreateServiceFromTemplateMessageBody.h"
#include "CreateServiceMessageBody.h"
#include "DeleteApplicationMessageBody.h"
#include "MoveNextUpgradeDomainMessageBody.h"
#include "ProvisionFabricBody.h"
#include "RollbackApplicationUpgradeMessageBody.h"
#include "UpdateApplicationUpgradeMessageBody.h"
#include "UpdateFabricUpgradeMessageBody.h"
#include "FabricVersionMessageBody.h"
#include "ClusterManagerTcpMessage.h"
#include "CreateComposeDeploymentRequestHeader.h"
#include "UpgradeComposeDeploymentRequestHeader.h"
#include "DeleteComposeDeploymentMessageBody.h"
#include "DeleteSingleInstanceDeploymentMessageBody.h"
#include "RollbackComposeDeploymentMessageBody.h"
#include "ContainerOperationTcpMessage.h"
#include "CreateVolumeMessageBody.h"
#include "DeleteVolumeMessageBody.h"
#include "VolumeOperationTcpMessage.h"
