module;

#include "ServiceModel/management/ResourceMonitor/ResourceMonitorTypes.h"

export module opensf.servicemodel.resourcemonitor;

export namespace Common
{
    using ::Common::DateTime;
}

export namespace Hosting2
{
    using ::Hosting2::CodePackageInstanceIdentifier;
}

export namespace Reliability
{
    using ::Reliability::PartitionId;
}

export namespace Management::ResourceMonitor
{
    using ::Management::ResourceMonitor::ApplicationHostEvent;
    using ::Management::ResourceMonitor::HostUpdateRM;
    using ::Management::ResourceMonitor::ResourceMeasurement;
    using ::Management::ResourceMonitor::ResourceMeasurementRequest;
    using ::Management::ResourceMonitor::ResourceMeasurementResponse;
    using ::Management::ResourceMonitor::ResourceMonitorServiceRegistration;
    using ::Management::ResourceMonitor::ResourceMonitorServiceRegistrationResponse;
    using ::Management::ResourceMonitor::ResourceUsage;
    using ::Management::ResourceMonitor::ResourceUsageReport;
}
