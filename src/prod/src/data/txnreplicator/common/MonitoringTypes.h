#pragma once

#ifdef OPENSF_STORAGE_CORE
import opensf.data.monitoring;
#else
#include "Common/ApiMonitoring.MonitoringComponent.h"
#endif
#include "Common/SequenceNumber.h"
#include "Common/SystemHealthReportCode.h"
namespace Reliability::ReplicationComponent
{
    class IReplicatorHealthClient;
    using IReplicatorHealthClientSPtr = std::shared_ptr<IReplicatorHealthClient>;
}
#include "Reliability/Replication/IReplicatorHealthClient.h"
#include "ApiMonitoringWrapper.h"
