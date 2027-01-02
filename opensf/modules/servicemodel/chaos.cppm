module;

#include "Serialization.h"

#include "../common/AsyncCallback.h"
#include "ServiceModel/management/FaultAnalysisService/Chaos/ChaosTypes.h"
#include "ServiceModel/management/FaultAnalysisService/FASResource.h"
#include "ServiceModel/management/FaultAnalysisService/Chaos/ChaosScheduleStatus.h"
#include "ServiceModel/management/FaultAnalysisService/Chaos/ChaosStatus.h"

export module opensf.servicemodel.chaos;

export namespace Common
{
    using ::Common::DateTime;
}

export namespace ServiceModel
{
    using ::ServiceModel::ClusterHealthPolicy;
    using ::ServiceModel::QueryPagingDescription;
    using ::ServiceModel::ServiceModelConfig;
    using ::ServiceModel::StringList;
}

export namespace Management::FaultAnalysisService
{
    using ::Management::FaultAnalysisService::GetChaosEventsMessageBody;
    using ::Management::FaultAnalysisService::GetChaosReportMessageBody;
    using ::Management::FaultAnalysisService::StartChaosMessageBody;
    using ::Management::FaultAnalysisService::StopChaosMessageBody;
    using ::Management::FaultAnalysisService::ChaosDescription;
    using ::Management::FaultAnalysisService::ChaosEvent;
    using ::Management::FaultAnalysisService::ChaosEventBase;
    using ::Management::FaultAnalysisService::ChaosEventBaseSPtr;
    using ::Management::FaultAnalysisService::ChaosEventSerializationTypeActivator;
    using ::Management::FaultAnalysisService::ChaosEventsFilter;
    using ::Management::FaultAnalysisService::ChaosEventsSegment;
    using ::Management::FaultAnalysisService::ChaosParameters;
    using ::Management::FaultAnalysisService::ChaosReport;
    using ::Management::FaultAnalysisService::ChaosReportFilter;
    using ::Management::FaultAnalysisService::ChaosSchedule;
    using ::Management::FaultAnalysisService::ChaosScheduleDescription;
    using ::Management::FaultAnalysisService::ChaosScheduleJob;
    using ::Management::FaultAnalysisService::ChaosScheduleJobActiveDays;
    using ::Management::FaultAnalysisService::ChaosScheduleTimeRangeUtc;
    using ::Management::FaultAnalysisService::ChaosScheduleTimeUtc;
    using ::Management::FaultAnalysisService::ChaosTargetFilter;
    using ::Management::FaultAnalysisService::EventContextMap;
    using ::Management::FaultAnalysisService::ExecutingFaultsEvent;
    using ::Management::FaultAnalysisService::FASResource;
    using ::Management::FaultAnalysisService::GetChaosEventsDescription;
    using ::Management::FaultAnalysisService::GetChaosEventsMessageBody;
    using ::Management::FaultAnalysisService::GetChaosReportDescription;
    using ::Management::FaultAnalysisService::GetChaosReportMessageBody;
    using ::Management::FaultAnalysisService::GetChaosReportReplyMessageBody;
    using ::Management::FaultAnalysisService::SetChaosScheduleDescription;
    using ::Management::FaultAnalysisService::StartChaosDescription;
    using ::Management::FaultAnalysisService::StartChaosMessageBody;
    using ::Management::FaultAnalysisService::StartedEvent;
    using ::Management::FaultAnalysisService::StopChaosMessageBody;
    using ::Management::FaultAnalysisService::StoppedEvent;
    using ::Management::FaultAnalysisService::TestErrorEvent;
    using ::Management::FaultAnalysisService::ValidationFailedEvent;
    using ::Management::FaultAnalysisService::WaitingEvent;

    namespace ChaosScheduleStatus
    {
        using ::Management::FaultAnalysisService::ChaosScheduleStatus::Enum;
        using enum ::Management::FaultAnalysisService::ChaosScheduleStatus::Enum;
        using ::Management::FaultAnalysisService::ChaosScheduleStatus::EnumFromString;
        using ::Management::FaultAnalysisService::ChaosScheduleStatus::EnumToString;
        using ::Management::FaultAnalysisService::ChaosScheduleStatus::WriteToTextWriter;
        using ::Management::FaultAnalysisService::ChaosScheduleStatus::FromPublicApi;
        using ::Management::FaultAnalysisService::ChaosScheduleStatus::ToPublicApi;
        using ::Management::FaultAnalysisService::ChaosScheduleStatus::ToString;
    }

    namespace ChaosStatus
    {
        using ::Management::FaultAnalysisService::ChaosStatus::Enum;
        using enum ::Management::FaultAnalysisService::ChaosStatus::Enum;
        using ::Management::FaultAnalysisService::ChaosStatus::EnumFromString;
        using ::Management::FaultAnalysisService::ChaosStatus::EnumToString;
        using ::Management::FaultAnalysisService::ChaosStatus::WriteToTextWriter;
        using ::Management::FaultAnalysisService::ChaosStatus::FromPublicApi;
        using ::Management::FaultAnalysisService::ChaosStatus::ToPublicApi;
        using ::Management::FaultAnalysisService::ChaosStatus::ToString;
    }
}
