module;

#include <cstdint>
#include "Serialization.h"

#include "Common/ActivityId.h"
#include "Common/CommonConfig.h"
#include "Common/FormatHandler.h"
#include "Common/TraceEvent.h"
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
#include "ServiceModel/reliability/failover/VersionedConsistencyUnitId.h"
#include "ServiceModel/reliability/failover/NodeUpgradePhase.h"
#include "ServiceModel/reliability/failover/UpgradeSafetyCheckKind.h"
#include "ServiceModel/reliability/failover/UpgradeSafetyCheck.h"
#include "ServiceModel/reliability/failover/UpgradeProgress.h"
#include "ServiceModel/reliability/failover/AddRemoveIncrementalNamedPartitionScalingMechanism.h"
#include "ServiceModel/reliability/failover/InstanceCountScalingMechanism.h"
#include "ServiceModel/reliability/failover/AveragePartitionLoadScalingTrigger.h"
#include "ServiceModel/reliability/failover/AverageServiceLoadScalingTrigger.h"
#include "ServiceModel/reliability/failover/FaultType.h"
#include "ServiceModel/reliability/failover/NodeDeactivationIntent.h"
#include "ServiceModel/reliability/failover/NodeDeactivationStatus.h"
#include "ServiceModel/reliability/failover/ReconfigurationType.h"
#include "ServiceModel/reliability/failover/ScalingMechanismKind.h"
#include "ServiceModel/reliability/failover/ScalingTriggerKind.h"

export module opensf.servicemodel.failover;
import std;

template void Common::TraceEvent::AddEventField<std::uint64_t>(std::string &, std::string const &, size_t &);

// Force Clang to parse these delayed bodies with the formatting dependencies.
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
    using ::Reliability::AddRemoveIncrementalNamedPartitionScalingMechanism;
    using ::Reliability::ApplicationCapacityDescription;
    using ::Reliability::ApplicationMetricDescription;
    using ::Reliability::AveragePartitionLoadScalingTrigger;
    using ::Reliability::AverageServiceLoadScalingTrigger;
    using ::Reliability::ConsistencyUnitDescription;
    using ::Reliability::ConsistencyUnitId;
    using ::Reliability::VersionedConsistencyUnitId;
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

export namespace Reliability::FaultType
{
    using ::Reliability::FaultType::Enum;
    using enum ::Reliability::FaultType::Enum;
    using ::Reliability::FaultType::FromPublicAPI;
    using ::Reliability::FaultType::WriteToTextWriter;
    using ::Reliability::FaultType::Trace;
}

export namespace Reliability::NodeDeactivationIntent
{
    using ::Reliability::NodeDeactivationIntent::Enum;
    using enum ::Reliability::NodeDeactivationIntent::Enum;
    using ::Reliability::NodeDeactivationIntent::FromPublic;
    using ::Reliability::NodeDeactivationIntent::ToPublic;
    using ::Reliability::NodeDeactivationIntent::WriteToTextWriter;
    using ::Reliability::NodeDeactivationIntent::Trace;
}

export namespace Reliability::NodeDeactivationStatus
{
    using ::Reliability::NodeDeactivationStatus::Enum;
    using enum ::Reliability::NodeDeactivationStatus::Enum;
    using ::Reliability::NodeDeactivationStatus::ToPublic;
    using ::Reliability::NodeDeactivationStatus::WriteToTextWriter;
    using ::Reliability::NodeDeactivationStatus::Merge;
    using ::Reliability::NodeDeactivationStatus::Trace;
}

export namespace Reliability::NodeUpgradePhase
{
    using ::Reliability::NodeUpgradePhase::Enum;
    using enum ::Reliability::NodeUpgradePhase::Enum;
    using ::Reliability::NodeUpgradePhase::EnumFromString;
    using ::Reliability::NodeUpgradePhase::EnumToString;
    using ::Reliability::NodeUpgradePhase::WriteToTextWriter;
}

export namespace Reliability::ReconfigurationType
{
    using ::Reliability::ReconfigurationType::Enum;
    using enum ::Reliability::ReconfigurationType::Enum;
    using ::Reliability::ReconfigurationType::WriteToTextWriter;
    using ::Reliability::ReconfigurationType::ConvertToPublicReconfigurationType;
    using ::Reliability::ReconfigurationType::Trace;
}

export namespace Reliability::SafetyCheckKind
{
    using ::Reliability::SafetyCheckKind::Enum;
    using enum ::Reliability::SafetyCheckKind::Enum;
    using ::Reliability::SafetyCheckKind::EnumFromString;
    using ::Reliability::SafetyCheckKind::EnumToString;
    using ::Reliability::SafetyCheckKind::WriteToTextWriter;
}

export namespace Reliability::ScalingMechanismKind
{
    using ::Reliability::ScalingMechanismKind::Enum;
    using enum ::Reliability::ScalingMechanismKind::Enum;
    using ::Reliability::ScalingMechanismKind::EnumFromString;
    using ::Reliability::ScalingMechanismKind::EnumToString;
    using ::Reliability::ScalingMechanismKind::WriteToTextWriter;
}

export namespace Reliability::ScalingTriggerKind
{
    using ::Reliability::ScalingTriggerKind::Enum;
    using enum ::Reliability::ScalingTriggerKind::Enum;
    using ::Reliability::ScalingTriggerKind::EnumFromString;
    using ::Reliability::ScalingTriggerKind::EnumToString;
    using ::Reliability::ScalingTriggerKind::WriteToTextWriter;
}

export namespace Reliability::UpgradeSafetyCheckKind
{
    using ::Reliability::UpgradeSafetyCheckKind::Enum;
    using enum ::Reliability::UpgradeSafetyCheckKind::Enum;
    using ::Reliability::UpgradeSafetyCheckKind::EnumFromString;
    using ::Reliability::UpgradeSafetyCheckKind::EnumToString;
    using ::Reliability::UpgradeSafetyCheckKind::WriteToTextWriter;
}
