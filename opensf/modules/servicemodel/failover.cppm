module;

#include "Common/ActivityId.h"
#include "Common/CommonConfig.h"
#include "Common/FormatHandler.h"
#include "Common/TraceEventContext.h"
#include "Common/flags.h"
#include "ServiceModel/ServiceModelConfig.h"
#include "ServiceModel/reliability/failover/ServiceDescriptionTypes.h"
#include "ServiceModel/reliability/failover/SafetyCheckKind.h"
#include "ServiceModel/reliability/failover/SafetyCheck.h"
#include "ServiceModel/reliability/failover/NodeProgress.h"
#include "ServiceModel/reliability/failover/ApplicationMetricDescription.h"
#include "ServiceModel/reliability/failover/ApplicationCapacityDescription.h"
#include "ServiceModel/reliability/failover/Epoch.h"
#include "ServiceModel/reliability/failover/ServiceTableEntryNotification.h"
#include "ServiceModel/reliability/failover/ServiceNotificationFilterFlags.h"
#include "ServiceModel/reliability/failover/ServiceNotificationFilter.h"
#include "ServiceModel/reliability/failover/FailoverUnitId.h"
#include "ServiceModel/reliability/failover/NodeUpgradePhase.h"
#include "ServiceModel/reliability/failover/UpgradeSafetyCheckKind.h"
#include "ServiceModel/reliability/failover/UpgradeSafetyCheck.h"
#include "ServiceModel/reliability/failover/UpgradeProgress.h"
#include "ServiceModel/reliability/failover/AddRemoveIncrementalNamedPartitionScalingMechanism.h"
#include "ServiceModel/reliability/failover/InstanceCountScalingMechanism.h"
#include "ServiceModel/reliability/failover/AveragePartitionLoadScalingTrigger.h"
#include "ServiceModel/reliability/failover/AverageServiceLoadScalingTrigger.h"

export module opensf.servicemodel.failover;

// Force Clang to parse these delayed bodies with the XML and formatting dependencies.
template Common::ErrorCode Common::XmlWriter::WriteNumericAttribute(
    std::wstring const &, int &, std::wstring const &, std::wstring const &);
template std::wstring Common::detail::wformat_handler::operator()(
    std::wstring const &, std::wstring const &) const;
template void Common::TextWriter::WriteLine<std::wstring const &>(
    Common::StringLiteral, std::wstring const &);

export namespace Common
{
    using ::Common::Guid;
    using ::Common::NamingUri;
    using ::Common::TimeSpan;
    using ::Common::Uri;
}

export namespace Federation
{
    using ::Federation::NodeId;
    using ::Federation::NodeInstance;
}

export namespace ServiceModel
{
    using ::ServiceModel::Constants;
    using ::ServiceModel::ServiceModelConfig;
    using ::ServiceModel::ServicePackageVersionInstance;
    using ::ServiceModel::ServicePlacementPolicyDescription;
    using ::ServiceModel::ServiceTypeIdentifier;
}

export namespace Reliability
{
    using ::byte;
    using ::Reliability::AddRemoveIncrementalNamedPartitionScalingMechanism;
    using ::Reliability::ApplicationCapacityDescription;
    using ::Reliability::ApplicationMetricDescription;
    using ::Reliability::AveragePartitionLoadScalingTrigger;
    using ::Reliability::AverageServiceLoadScalingTrigger;
    using ::Reliability::ConsistencyUnitDescription;
    using ::Reliability::ConsistencyUnitId;
    using ::Reliability::Epoch;
    using ::Reliability::FailoverUnitId;
    using ::Reliability::GenerationNumber;
    using ::Reliability::InstanceCountScalingMechanism;
    using ::Reliability::KeyRange;
    using ::Reliability::NodeProgress;
    using ::Reliability::NodeUpgradeProgress;
    using ::Reliability::PartitionSafetyCheck;
    using ::Reliability::PartitionUpgradeSafetyCheck;
    using ::Reliability::SafetyCheck;
    using ::Reliability::SafetyCheckSPtr;
    using ::Reliability::SafetyCheckWrapper;
    using ::Reliability::ScalingMechanism;
    using ::Reliability::ScalingMechanismSPtr;
    using ::Reliability::ScalingTrigger;
    using ::Reliability::ScalingTriggerSPtr;
    using ::Reliability::SeedNodeSafetyCheck;
    using ::Reliability::SeedNodeUpgradeSafetyCheck;
    using ::Reliability::ServiceCorrelationDescription;
    using ::Reliability::ServiceDescription;
    using ::Reliability::ServiceLoadMetricDescription;
    using ::Reliability::ServiceNotificationFilter;
    using ::Reliability::ServiceNotificationFilterFlags;
    using ::Reliability::ServiceNotificationFilterSPtr;
    using ::Reliability::ServiceReplicaSet;
    using ::Reliability::ServiceScalingPolicyDescription;
    using ::Reliability::ServiceTableEntry;
    using ::Reliability::ServiceTableEntryNotification;
    using ::Reliability::ServiceTableEntryNotificationSPtr;
    using ::Reliability::UpgradeDomainProgress;
    using ::Reliability::UpgradeSafetyCheck;
    using ::Reliability::UpgradeSafetyCheckSPtr;
    using ::Reliability::UpgradeSafetyCheckWrapper;
}
