module;

#include "Common/FabricSerializer.h"
#include "Common/ApiMonitoring.MonitoringComponent.h"

export module opensf.data.monitoring;

export namespace Federation { using ::Federation::NodeInstance; }
export namespace Common { using ::Common::ComponentRoot; }

export namespace Common::ApiMonitoring
{
    using ::Common::ApiMonitoring::ApiCallDescription;
    using ::Common::ApiMonitoring::ApiCallDescriptionSPtr;
    using ::Common::ApiMonitoring::ApiNameDescription;
    using ::Common::ApiMonitoring::MonitoringComponent;
    using ::Common::ApiMonitoring::MonitoringComponentConstructorParameters;
    using ::Common::ApiMonitoring::MonitoringComponentMetadata;
    using ::Common::ApiMonitoring::MonitoringComponentUPtr;
    using ::Common::ApiMonitoring::MonitoringData;
    using ::Common::ApiMonitoring::MonitoringHealthEvent;
    using ::Common::ApiMonitoring::MonitoringHealthEventList;
    using ::Common::ApiMonitoring::MonitoringParameters;
}
