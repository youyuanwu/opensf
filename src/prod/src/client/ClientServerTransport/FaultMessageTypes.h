#pragma once

#include "ServiceMessageTypes.h"
#include "ServiceModel/SystemServiceMessageBody.h"
#include "SystemServiceTcpMessageBase.h"
#ifdef OPENSF_IMPORT_COMPONENTS
import opensf.servicemodel.faultanalysis;
import opensf.servicemodel.chaos;
#else
#include "ServiceModel/management/FaultAnalysisService/FaultAnalysisTypes.h"
#include "ServiceModel/management/FaultAnalysisService/Chaos/ChaosTypes.h"
#endif
#include "FaultAnalysisServiceTcpMessage.h"
