module;

#include <cstdint>
#include "Serialization.h"

#include "../common/AsyncCallback.h"
#include "Common/TraceEvent.h"
#include "ServiceModel/naming/NamingTypes.h"
#include "ServiceModel/SystemServiceApplicationNameHelper.h"
#include "ServiceModel/naming/NamePropertyOperationType.h"
#include "ServiceModel/naming/PartitionKind.h"
#include "ServiceModel/naming/PropertyBatchInfoType.h"

export module opensf.servicemodel.naming;
import std;

// Parse the delayed templates used by importers while their dependencies are visible.
template void Common::StringUtility::Split(
    std::wstring const &, std::vector<std::wstring> &, std::wstring const &, bool);
template void Common::TraceEventContext::Write(std::uint64_t const &);
template void Common::TraceEvent::AddEventField<std::wstring>(std::string &, std::string const &, size_t &);
template std::map<Reliability::ConsistencyUnitId, Naming::ServiceLocationVersion>::map(
    Naming::PartitionVersionMap const &);

export namespace Common
{
    using ::Common::ActivityId;
    using ::Common::ByteBuffer;
    using ::Common::CommonConfig;
    using ::Common::DateTime;
    using ::Common::FabricSerializer;
    using ::Common::Guid;
    using ::Common::NamingUri;
    using ::Common::TimeSpan;
    using ::Common::Uri;
    using ::Common::VersionRangeCollection;
    using ::Common::VersionRangeCollectionSPtr;
}

export namespace ServiceModel
{
    using ::ServiceModel::ApplicationIdentifier;
    using ::ServiceModel::Constants;
    using ::ServiceModel::ClientServerMessageBody;
    using ::ServiceModel::CServiceGroupDescription;
    using ::ServiceModel::CServiceGroupMemberDescription;
    using ::ServiceModel::CServiceGroupMemberLoadMetricDescription;
    using ::ServiceModel::NamingUriWrapper;
    using ::ServiceModel::PartitionedServiceDescWrapper;
    using ::ServiceModel::ServiceGroupDescriptionAdaptor;
    using ::ServiceModel::ServiceGroupMemberDescriptionAdaptor;
    using ::ServiceModel::ServiceModelConfig;
    using ::ServiceModel::ServicePartitionInformation;
    using ::ServiceModel::ServicePlacementPolicyDescription;
    using ::ServiceModel::ServiceTypeIdentifier;
    using ::ServiceModel::ServicePackageIdentifier;
    using ::ServiceModel::SystemServiceApplicationNameHelper;
    namespace ServicePackageActivationMode
    {
        using ::ServiceModel::ServicePackageActivationMode::Enum;
        using ::ServiceModel::ServicePackageActivationMode::EnumFromString;
        using ::ServiceModel::ServicePackageActivationMode::EnumToString;
        using ::ServiceModel::ServicePackageActivationMode::FromPublicApi;
        using ::ServiceModel::ServicePackageActivationMode::ToPublicApi;
        using ::ServiceModel::ServicePackageActivationMode::SharedProcess;
        using ::ServiceModel::ServicePackageActivationMode::WriteToTextWriter;
    }
}

export namespace AccessControl
{
    using ::AccessControl::FabricAcl;
}

export namespace Federation
{
    using ::Federation::NodeId;
    using ::Federation::NodeInstance;
}

export namespace ServiceModel::PartitionSchemeDescription
{
    using ::ServiceModel::PartitionSchemeDescription::EnumFromString;
    using ::ServiceModel::PartitionSchemeDescription::EnumToString;
}

export namespace Reliability
{
    using ::Reliability::ConsistencyUnitDescription;
    using ::Reliability::ConsistencyUnitId;
    using ::Reliability::GenerationNumber;
    using ::Reliability::ServiceCorrelationDescription;
    using ::Reliability::ServiceDescription;
    using ::Reliability::ServiceLoadMetricDescription;
    using ::Reliability::ServiceReplicaSet;
    using ::Reliability::ServiceScalingPolicyDescription;
    using ::Reliability::ServiceTableEntry;
    using ::Reliability::ServiceTableEntrySPtr;
    using ::Reliability::ServiceTableEntryNotificationSPtr;
}

export namespace Naming
{
    using ::Naming::AddressDetectionFailure;
    using ::Naming::AddressDetectionFailureSPtr;
    using ::Naming::BinaryPropertyValueDescription;
    using ::Naming::CheckExistsPropertyBatchOperationDescription;
    using ::Naming::CheckExistsPropertyBatchOperationDescriptionSPtr;
    using ::Naming::CheckSequencePropertyBatchOperationDescription;
    using ::Naming::CheckSequencePropertyBatchOperationDescriptionSPtr;
    using ::Naming::CheckValuePropertyBatchOperationDescription;
    using ::Naming::CheckValuePropertyBatchOperationDescriptionSPtr;
    using ::Naming::CreateServiceMessageBody;
    using ::Naming::DoublePropertyValueDescription;
    using ::Naming::EnumeratePropertiesRequest;
    using ::Naming::EnumeratePropertiesResult;
    using ::Naming::EnumeratePropertiesToken;
    using ::Naming::EnumerateSubNamesRequest;
    using ::Naming::EnumerateSubNamesResult;
    using ::Naming::EnumerateSubNamesToken;
    using ::Naming::GatewayDescription;
    using ::Naming::GatewayDescriptionSPtr;
    using ::Naming::GetAclRequest;
    using ::Naming::GetPropertyBatchOperationDescription;
    using ::Naming::GetPropertyBatchOperationDescriptionSPtr;
    using ::Naming::GuidPropertyValueDescription;
    using ::Naming::Int64PropertyValueDescription;
    using ::Naming::NameDescription;
    using ::Naming::NameProperty;
    using ::Naming::NamePropertyMetadata;
    using ::Naming::NamePropertyMetadataResult;
    using ::Naming::NamePropertyOperation;
    using ::Naming::NamePropertyOperationBatch;
    using ::Naming::NamePropertyOperationBatchResult;
    using ::Naming::NamePropertyResult;
    using ::Naming::NamePropertyStoreData;
    using ::Naming::NameRangeTuple;
    using ::Naming::NameRangeTupleUPtr;
    using ::Naming::NamedRepartitionDescription;
    using ::Naming::NamingErrorCategories;
    using ::Naming::PagedPropertyInfoList;
    using ::Naming::PagedSubNameInfoList;
    using ::Naming::PartitionInfo;
    using ::Naming::PartitionKey;
    using ::Naming::PartitionVersionMap;
    using ::Naming::PartitionedServiceDescriptor;
    using ::Naming::PartitionedServiceDescriptorSPtr;
    using ::Naming::PropertyBatchDescription;
    using ::Naming::PropertyBatchInfo;
    using ::Naming::PropertyBatchOperationTypeActivator;
    using ::Naming::PropertyValueTypeActivator;
    using ::Naming::PropertyBatchOperationDescription;
    using ::Naming::PropertyBatchOperationDescriptionSPtr;
    using ::Naming::PropertyDescription;
    using ::Naming::PropertyInfo;
    using ::Naming::PropertyValueDescription;
    using ::Naming::PropertyValueDescriptionSPtr;
    using ::Naming::PropertyValueDescriptionUPtr;
    using ::Naming::PutPropertyBatchOperationDescription;
    using ::Naming::PutPropertyBatchOperationDescriptionSPtr;
    using ::Naming::RepartitionDescription;
    using ::Naming::ResolvedServicePartition;
    using ::Naming::ResolvedServicePartitionMetadata;
    using ::Naming::ResolvedServicePartitionMetadataSPtr;
    using ::Naming::ResolvedServicePartitionSPtr;
    using ::Naming::ResolvedServicePartitionWrapper;
    using ::Naming::ServiceEndpointInformationWrapper;
    using ::Naming::ServiceEndpointsUtility;
    using ::Naming::ServiceGroupDescriptor;
    using ::Naming::ServiceGroupServiceDescription;
    using ::Naming::ServiceLocationNotificationRequestData;
    using ::Naming::ServiceLocationVersion;
    using ::Naming::ServiceNotification;
    using ::Naming::ServiceNotificationPageId;
    using ::Naming::ServiceNotificationSPtr;
    using ::Naming::ServiceNotificationUPtr;
    using ::Naming::ServiceResolutionRequestData;
    using ::Naming::ServiceUpdateDescription;
    using ::Naming::SetAclRequest;
    using ::Naming::StringPropertyValueDescription;
}

export namespace Naming::NamePropertyOperationType
{
    using ::Naming::NamePropertyOperationType::Enum;
    using enum ::Naming::NamePropertyOperationType::Enum;
    using ::Naming::NamePropertyOperationType::WriteToTextWriter;
}

export namespace Naming::PartitionKind
{
    using ::Naming::PartitionKind::Enum;
    using enum ::Naming::PartitionKind::Enum;
    using ::Naming::PartitionKind::EnumFromString;
    using ::Naming::PartitionKind::EnumToString;
    using ::Naming::PartitionKind::WriteToTextWriter;
    using ::Naming::PartitionKind::FromPublicApi;
}

export namespace Naming::PropertyBatchInfoType
{
    using ::Naming::PropertyBatchInfoType::Enum;
    using enum ::Naming::PropertyBatchInfoType::Enum;
    using ::Naming::PropertyBatchInfoType::EnumFromString;
    using ::Naming::PropertyBatchInfoType::EnumToString;
    using ::Naming::PropertyBatchInfoType::WriteToTextWriter;
}
