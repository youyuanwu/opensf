module;

#include "Serialization.h"

#include <unordered_set>
#include "../common/AsyncCallback.h"
#include "ServiceModel/modelV2/ModelV2Types.h"
#include "Common/NamingUri.h"
#include "ServiceModel/IPageContinuationToken.h"
#include "ServiceModel/SingleInstanceDeploymentStatus.h"
#include "ServiceModel/QueryArgumentMap.h"
#include "ServiceModel/QueryPagingDescription.h"
#include "ServiceModel/SingleInstanceDeploymentQueryResult.h"
#include "ServiceModel/ReplicaResourceQueryResult.h"
#include "ServiceModel/modelV2/ApplicationDescriptionQueryResult.h"
#include "ServiceModel/modelV2/ContainerServiceQueryResult.h"
#include "ServiceModel/modelV2/NetworkResourceDescriptionQueryResult.h"
#include "ServiceModel/modelV2/VolumeQueryDescription.h"
#include "ServiceModel/modelV2/VolumeQueryResult.h"
#include "ServiceModel/modelV2/GatewayResourceQueryDescription.h"
#include "ServiceModel/modelV2/ApplicationScopedVolumeProvider.h"
#include "ServiceModel/modelV2/DiagnosticsSinkKind.h"
#include "ServiceModel/modelV2/HttpHeaderMatchType.h"
#include "ServiceModel/modelV2/HttpPathMatchType.h"

export module opensf.servicemodel.modelv2;
import std;

// Query dispatch and paging instantiate these operations for each model family.
using ApplicationResource = ServiceModel::ModelV2::ApplicationDescriptionQueryResult;
using ApplicationResourceMap = std::map<std::wstring, ApplicationResource>;
template std::pair<ApplicationResourceMap::iterator, bool> ApplicationResourceMap::insert(
    std::pair<std::wstring &&, ApplicationResource &&> &&);
template ApplicationResourceMap::const_iterator ApplicationResourceMap::find(std::wstring const &) const;
template Serialization::Status FabricSerializationHelper::Write(std::unique_ptr<ApplicationResource> &);
template Serialization::Status FabricSerializationHelper::Read(
    std::unique_ptr<ApplicationResource> &, Serialization::FabricActivatorFunction);

// Parse the validation sets while the libc++ templates are visible.
template std::unordered_set<std::wstring>::~unordered_set();
template std::unordered_set<unsigned int>::~unordered_set();
template std::pair<std::unordered_set<std::wstring>::iterator, bool>
    std::unordered_set<std::wstring>::insert(std::wstring const &);
template std::pair<std::unordered_set<unsigned int>::iterator, bool>
    std::unordered_set<unsigned int>::insert(unsigned int const &);
template std::unordered_set<std::wstring>::iterator std::unordered_set<std::wstring>::find(std::wstring const &);

export namespace Common
{
    using ::Common::NamingUri;
}

export namespace ServiceModel
{
    using ::ServiceModel::NetworkDescription;
    using ::ServiceModel::QueryArgumentMap;
    using ::ServiceModel::QueryPagingDescription;
    using ::ServiceModel::ReplicaResourceQueryResult;
    using ::ServiceModel::SingleInstanceDeploymentQueryResult;

    namespace SingleInstanceDeploymentStatus
    {
        using ::ServiceModel::SingleInstanceDeploymentStatus::EnumFromString;
        using ::ServiceModel::SingleInstanceDeploymentStatus::EnumToString;
    }
}

export namespace Management::ClusterManager
{
    using ::Management::ClusterManager::VolumeDescriptionSPtr;
}

export namespace ServiceModel::ModelV2
{
    namespace AutoScalingMechanismKind
    {
        using ::ServiceModel::ModelV2::AutoScalingMechanismKind::Enum;
        using ::ServiceModel::ModelV2::AutoScalingMechanismKind::AddRemoveReplica;
        using ::ServiceModel::ModelV2::AutoScalingMechanismKind::EnumFromString;
        using ::ServiceModel::ModelV2::AutoScalingMechanismKind::EnumToString;
    }
    namespace AutoScalingMetricKind
    {
        using ::ServiceModel::ModelV2::AutoScalingMetricKind::Enum;
        using ::ServiceModel::ModelV2::AutoScalingMetricKind::Resource;
        using ::ServiceModel::ModelV2::AutoScalingMetricKind::EnumFromString;
        using ::ServiceModel::ModelV2::AutoScalingMetricKind::EnumToString;
    }
    namespace AutoScalingTriggerKind
    {
        using ::ServiceModel::ModelV2::AutoScalingTriggerKind::Enum;
        using ::ServiceModel::ModelV2::AutoScalingTriggerKind::AverageLoad;
        using ::ServiceModel::ModelV2::AutoScalingTriggerKind::EnumFromString;
        using ::ServiceModel::ModelV2::AutoScalingTriggerKind::EnumToString;
    }
    namespace DiagnosticsSinkKind
    {
        using ::ServiceModel::ModelV2::DiagnosticsSinkKind::Enum;
        using enum ::ServiceModel::ModelV2::DiagnosticsSinkKind::Enum;
        using ::ServiceModel::ModelV2::DiagnosticsSinkKind::ToPublicApi;
        using ::ServiceModel::ModelV2::DiagnosticsSinkKind::FromPublicApi;
        using ::ServiceModel::ModelV2::DiagnosticsSinkKind::ToString;
        using ::ServiceModel::ModelV2::DiagnosticsSinkKind::WriteToTextWriter;
    }
    namespace ApplicationScopedVolumeProvider
    {
        using ::ServiceModel::ModelV2::ApplicationScopedVolumeProvider::Enum;
        using enum ::ServiceModel::ModelV2::ApplicationScopedVolumeProvider::Enum;
        using ::ServiceModel::ModelV2::ApplicationScopedVolumeProvider::EnumFromString;
        using ::ServiceModel::ModelV2::ApplicationScopedVolumeProvider::EnumToString;
        using ::ServiceModel::ModelV2::ApplicationScopedVolumeProvider::WriteToTextWriter;
    }
    namespace GatewayResourceStatus
    {
        using ::ServiceModel::ModelV2::GatewayResourceStatus::Enum;
        using enum ::ServiceModel::ModelV2::GatewayResourceStatus::Enum;
        using ::ServiceModel::ModelV2::GatewayResourceStatus::EnumFromString;
        using ::ServiceModel::ModelV2::GatewayResourceStatus::EnumToString;
    }
    namespace PathMatchType
    {
        using ::ServiceModel::ModelV2::PathMatchType::Enum;
        using enum ::ServiceModel::ModelV2::PathMatchType::Enum;
        using ::ServiceModel::ModelV2::PathMatchType::EnumFromString;
        using ::ServiceModel::ModelV2::PathMatchType::EnumToString;
        using ::ServiceModel::ModelV2::PathMatchType::WriteToTextWriter;
    }

    using ::ServiceModel::ModelV2::AddRemoveReplicaScalingMechanism;
    using ::ServiceModel::ModelV2::ApplicationDescription;
    using ::ServiceModel::ModelV2::ApplicationDescriptionQueryResult;
    using ::ServiceModel::ModelV2::ApplicationProperties;
    using ::ServiceModel::ModelV2::ApplicationScopedVolume;
    using ::ServiceModel::ModelV2::ApplicationScopedVolumeCreationParameters;
    using ::ServiceModel::ModelV2::ApplicationScopedVolumeCreationParametersSPtr;
    using ::ServiceModel::ModelV2::ApplicationScopedVolumeCreationParametersVolumeDisk;
    using ::ServiceModel::ModelV2::ApplicationScopedVolumeCreationParametersVolumeDiskBase;
    using ::ServiceModel::ModelV2::AutoScalingMechanism;
    using ::ServiceModel::ModelV2::AutoScalingMechanismSPtr;
    using ::ServiceModel::ModelV2::AutoScalingMetric;
    using ::ServiceModel::ModelV2::AutoScalingMetricSPtr;
    using ::ServiceModel::ModelV2::AutoScalingPolicy;
    using ::ServiceModel::ModelV2::AutoScalingResourceMetric;
    using ::ServiceModel::ModelV2::AutoScalingTrigger;
    using ::ServiceModel::ModelV2::AutoScalingTriggerSPtr;
    using ::ServiceModel::ModelV2::AverageLoadScalingTrigger;
    using ::ServiceModel::ModelV2::AzureInternalMonitoringPipelineSink;
    using ::ServiceModel::ModelV2::CodePackageInstanceView;
    using ::ServiceModel::ModelV2::CodePackageResourceDescription;
    using ::ServiceModel::ModelV2::CodePackageResources;
    using ::ServiceModel::ModelV2::ContainerCodePackageDescription;
    using ::ServiceModel::ModelV2::ContainerEndpointDescription;
    using ::ServiceModel::ModelV2::ContainerLabel;
    using ::ServiceModel::ModelV2::ContainerServiceDescription;
    using ::ServiceModel::ModelV2::ContainerServiceProperties;
    using ::ServiceModel::ModelV2::ContainerServiceQueryResult;
    using ::ServiceModel::ModelV2::ContainerVolumeRef;
    using ::ServiceModel::ModelV2::DiagnosticsDescription2;
    using ::ServiceModel::ModelV2::DiagnosticsRef;
    using ::ServiceModel::ModelV2::DiagnosticsSinkBase;
    using ::ServiceModel::ModelV2::DiagnosticsSinkBaseSPtr;
    using ::ServiceModel::ModelV2::EndpointRef;
    using ::ServiceModel::ModelV2::GatewayDestination;
    using ::ServiceModel::ModelV2::GatewayProperties;
    using ::ServiceModel::ModelV2::GatewayResourceDescription;
    using ::ServiceModel::ModelV2::GatewayResourceQueryDescription;
    using ::ServiceModel::ModelV2::HttpConfig;
    using ::ServiceModel::ModelV2::HttpHostNameConfig;
    using ::ServiceModel::ModelV2::HttpRouteConfig;
    using ::ServiceModel::ModelV2::HttpRouteMatchHeader;
    using ::ServiceModel::ModelV2::HttpRouteMatchPath;
    using ::ServiceModel::ModelV2::HttpRouteMatchRule;
    using ::ServiceModel::ModelV2::ImageRegistryCredential;
    using ::ServiceModel::ModelV2::IndependentVolumeRef;
    using ::ServiceModel::ModelV2::InstanceState;
    using ::ServiceModel::ModelV2::ModelType;
    using ::ServiceModel::ModelV2::NetworkProperties;
    using ::ServiceModel::ModelV2::NetworkRef;
    using ::ServiceModel::ModelV2::NetworkResourceDescription;
    using ::ServiceModel::ModelV2::NetworkResourceDescriptionQueryResult;
    using ::ServiceModel::ModelV2::ReliableCollectionsRef;
    using ::ServiceModel::ModelV2::ResourceDescription;
    using ::ServiceModel::ModelV2::ServicePropertiesBase;
    using ::ServiceModel::ModelV2::ServiceReplicaDescription;
    using ::ServiceModel::ModelV2::SettingDescription;
    using ::ServiceModel::ModelV2::TcpConfig;
    using ::ServiceModel::ModelV2::VolumeQueryDescription;
    using ::ServiceModel::ModelV2::VolumeQueryResult;
}

export namespace ServiceModel::ModelV2::HeaderMatchType
{
    using ::ServiceModel::ModelV2::HeaderMatchType::Enum;
    using enum ::ServiceModel::ModelV2::HeaderMatchType::Enum;
    using ::ServiceModel::ModelV2::HeaderMatchType::EnumFromString;
    using ::ServiceModel::ModelV2::HeaderMatchType::EnumToString;
    using ::ServiceModel::ModelV2::HeaderMatchType::WriteToTextWriter;
}
