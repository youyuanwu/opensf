#pragma once

#include "Common/FabricComponent.h"
#include "Common/ReferencePointer.h"
#include "Common/TextTraceComponent.h"
#include "Common/Timer.h"
#include "ServiceModel/HealthReportTypes.h"
#include "ServiceModel/management/HealthManager/SequenceStreamId.h"
#include "client/ClientPointers.h"
#include "client/INotificationClientSettings.h"
#include "client/FabricClientInternalSettingsHolder.h"

namespace Management::HealthManager
{
    class GetSequenceStreamProgressMessageBody;
    class ReportHealthMessageBody;
}
namespace Client { class HealthReportingTransport; }

#include "client/HealthReportingComponent.h"
