#pragma once

#include "ServiceMessageTypes.h"
#ifdef OPENSF_IMPORT_COMPONENTS
import opensf.servicemodel.health;
#else
#include "ServiceModel/HealthReportTypes.h"
#endif
#include "ServiceModel/management/HealthManager/SequenceStreamInformation.h"
#include "ServiceModel/management/HealthManager/SequenceStreamId.h"
#include "ServiceModel/management/HealthManager/ReportHealthMessageBody.h"
#include "ServiceModel/management/HealthManager/GetSequenceStreamProgressMessageBody.h"
#include "HealthManagerTcpMessage.h"
