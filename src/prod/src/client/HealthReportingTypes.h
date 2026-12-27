#pragma once

#include "Common/ActivityId.h"
#include "Common/AsyncOperationFwd.h"
#include "Common/ComponentRoot.h"
#include "Common/FabricComponent.h"
#include "Common/FabricSerializer.h"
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
