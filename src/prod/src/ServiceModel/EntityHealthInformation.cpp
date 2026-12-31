// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/Global.h"
#include "Common/ScopedHeap.h"
#include "Common/SizeEstimationMacros.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.common.serialization;
import opensf.fabrictypes;
import opensf.servicemodel.health;

using namespace Common;
using namespace ServiceModel;
using enum FABRIC_HEALTH_REPORT_KIND;

GlobalWString EntityHealthInformation::Delimiter = make_global<std::wstring>(L"+");

INITIALIZE_BASE_DYNAMIC_SIZE_ESTIMATION(EntityHealthInformation)

bool EntityHealthInformation::LessThanComparitor::operator() (
    EntityHealthInformationSPtr const & first, 
    EntityHealthInformationSPtr const & second) const
{
    ASSERT_IFNOT(first, "EntityHealthInformationSPtr first should exist");
    ASSERT_IFNOT(second, "EntityHealthInformationSPtr second should exist");
    return first->EntityId < second->EntityId;
}

EntityHealthInformation::EntityHealthInformation()
    : kind_(FABRIC_HEALTH_REPORT_KIND_INVALID)
    , entityId_()
{
}

EntityHealthInformation::EntityHealthInformation(FABRIC_HEALTH_REPORT_KIND kind)
    : kind_(kind)
    , entityId_()
{
}

EntityHealthInformation::~EntityHealthInformation()
{
}

EntityHealthInformationSPtr EntityHealthInformation::CreateClusterEntityHealthInformation()
{
    return std::make_shared<ClusterEntityHealthInformation>();
}

EntityHealthInformationSPtr EntityHealthInformation::CreatePartitionEntityHealthInformation(
    Guid const& partitionId)
{
    return std::make_shared<PartitionEntityHealthInformation>(partitionId);
}

EntityHealthInformationSPtr EntityHealthInformation::CreateStatefulReplicaEntityHealthInformation(
    Guid const& partitionId,
    FABRIC_REPLICA_ID replicaId,
    FABRIC_INSTANCE_ID replicaInstanceId)
{
    return std::make_shared<StatefulReplicaEntityHealthInformation>(partitionId, replicaId, replicaInstanceId);
}

EntityHealthInformationSPtr EntityHealthInformation::CreateStatelessInstanceEntityHealthInformation(
    Guid const& partitionId,
    FABRIC_INSTANCE_ID instanceId)
{
    return std::make_shared<StatelessInstanceEntityHealthInformation>(partitionId, instanceId);
}

EntityHealthInformationSPtr EntityHealthInformation::CreateNodeEntityHealthInformation(
    LargeInteger const& nodeId,
    std::wstring const& nodeName,
    FABRIC_NODE_INSTANCE_ID nodeInstanceId)
{
    return std::make_shared<NodeEntityHealthInformation>(nodeId, nodeName, nodeInstanceId);
}

EntityHealthInformationSPtr EntityHealthInformation::CreateDeployedServicePackageEntityHealthInformation(
    std::wstring const & applicationName,          
    std::wstring const & serviceManifestName,
    std::wstring const & servicePackageActivationId,
    Common::LargeInteger const & nodeId,
    std::wstring const & nodeName,
    FABRIC_INSTANCE_ID servicePackageInstanceId)
{
    return std::make_shared<DeployedServicePackageEntityHealthInformation>(applicationName, serviceManifestName, servicePackageActivationId, nodeId, nodeName, servicePackageInstanceId);
}

EntityHealthInformationSPtr EntityHealthInformation::CreateDeployedApplicationEntityHealthInformation(
    std::wstring const & applicationName,      
    Common::LargeInteger const & nodeId,
    std::wstring const & nodeName,
    FABRIC_INSTANCE_ID applicationInstanceId)
{
    return std::make_shared<DeployedApplicationEntityHealthInformation>(applicationName, nodeId, nodeName, applicationInstanceId);
}

EntityHealthInformationSPtr EntityHealthInformation::CreateServiceEntityHealthInformation(
    std::wstring const & serviceName, FABRIC_INSTANCE_ID instanceId)
{
    return std::make_shared<ServiceEntityHealthInformation>(serviceName, instanceId);
}

EntityHealthInformationSPtr EntityHealthInformation::CreateApplicationEntityHealthInformation(
    std::wstring const & applicationName,
    FABRIC_INSTANCE_ID applicationInstanceId)
{
    return std::make_shared<ApplicationEntityHealthInformation>(applicationName, applicationInstanceId);
}

ErrorCode EntityHealthInformation::ToPublicApi(
    /* [in] */ Common::ScopedHeap &,
    /* [in] */ FABRIC_HEALTH_INFORMATION *,
    /* [out] */ FABRIC_HEALTH_REPORT & healthReport) const
{
    healthReport.Kind = FABRIC_HEALTH_REPORT_KIND_INVALID;
    healthReport.Value = nullptr;
    return ErrorCode::Success();
}

ErrorCode EntityHealthInformation::FromPublicApi(
    FABRIC_HEALTH_REPORT const &,
    /* [in][out] */ HealthInformation &,
    /* [out] */ AttributeList &)
{
    kind_ = FABRIC_HEALTH_REPORT_KIND_INVALID;
    return ErrorCode(ErrorCodeValue::InvalidArgument);
}

Serialization::IFabricSerializable * EntityHealthInformation::FabricSerializerActivator(
    Serialization::FabricTypeInformation typeInformation)
{
    if (typeInformation.buffer == nullptr || 
        typeInformation.length != sizeof(FABRIC_HEALTH_REPORT_KIND))                                                   
    {                                                                                                                                           
        return nullptr;                                                                                                                         
    }                                                                                                                                           
                                                                                                                                                        
    FABRIC_HEALTH_REPORT_KIND kind = *(reinterpret_cast<FABRIC_HEALTH_REPORT_KIND const *>(typeInformation.buffer));
    return CreateNew(kind);
}

EntityHealthInformation * EntityHealthInformation::CreateNew(FABRIC_HEALTH_REPORT_KIND kind)      
{
    switch (kind)
    {
    case FABRIC_HEALTH_REPORT_KIND_CLUSTER:
        return EntityHealthInformationSerializationTypeActivator<FABRIC_HEALTH_REPORT_KIND_CLUSTER>::CreateNew();
    case FABRIC_HEALTH_REPORT_KIND_NODE:
        return EntityHealthInformationSerializationTypeActivator<FABRIC_HEALTH_REPORT_KIND_NODE>::CreateNew();
    case FABRIC_HEALTH_REPORT_KIND_PARTITION:
        return EntityHealthInformationSerializationTypeActivator<FABRIC_HEALTH_REPORT_KIND_PARTITION>::CreateNew();
    case FABRIC_HEALTH_REPORT_KIND_STATEFUL_SERVICE_REPLICA:
        return EntityHealthInformationSerializationTypeActivator<FABRIC_HEALTH_REPORT_KIND_STATEFUL_SERVICE_REPLICA>::CreateNew();
    case FABRIC_HEALTH_REPORT_KIND_STATELESS_SERVICE_INSTANCE:
        return EntityHealthInformationSerializationTypeActivator<FABRIC_HEALTH_REPORT_KIND_STATELESS_SERVICE_INSTANCE>::CreateNew();
    case FABRIC_HEALTH_REPORT_KIND_SERVICE:
        return EntityHealthInformationSerializationTypeActivator<FABRIC_HEALTH_REPORT_KIND_SERVICE>::CreateNew();    
    case FABRIC_HEALTH_REPORT_KIND_APPLICATION:
        return EntityHealthInformationSerializationTypeActivator<FABRIC_HEALTH_REPORT_KIND_APPLICATION>::CreateNew();    
    case FABRIC_HEALTH_REPORT_KIND_DEPLOYED_APPLICATION:
        return EntityHealthInformationSerializationTypeActivator<FABRIC_HEALTH_REPORT_KIND_DEPLOYED_APPLICATION>::CreateNew();    
    case FABRIC_HEALTH_REPORT_KIND_DEPLOYED_SERVICE_PACKAGE:
        return EntityHealthInformationSerializationTypeActivator<FABRIC_HEALTH_REPORT_KIND_DEPLOYED_SERVICE_PACKAGE>::CreateNew();    
    default: 
        return new EntityHealthInformation(FABRIC_HEALTH_REPORT_KIND_INVALID); 
    }
}

EntityHealthInformationSPtr EntityHealthInformation::CreateSPtr(FABRIC_HEALTH_REPORT_KIND kind)
{
    switch (kind)
    {
    case FABRIC_HEALTH_REPORT_KIND_CLUSTER:
        return EntityHealthInformationSerializationTypeActivator<FABRIC_HEALTH_REPORT_KIND_CLUSTER>::CreateSPtr();    
    case FABRIC_HEALTH_REPORT_KIND_NODE:
        return EntityHealthInformationSerializationTypeActivator<FABRIC_HEALTH_REPORT_KIND_NODE>::CreateSPtr();
    case FABRIC_HEALTH_REPORT_KIND_PARTITION:
        return EntityHealthInformationSerializationTypeActivator<FABRIC_HEALTH_REPORT_KIND_PARTITION>::CreateSPtr();
    case FABRIC_HEALTH_REPORT_KIND_STATEFUL_SERVICE_REPLICA:
        return EntityHealthInformationSerializationTypeActivator<FABRIC_HEALTH_REPORT_KIND_STATEFUL_SERVICE_REPLICA>::CreateSPtr();
    case FABRIC_HEALTH_REPORT_KIND_STATELESS_SERVICE_INSTANCE:
        return EntityHealthInformationSerializationTypeActivator<FABRIC_HEALTH_REPORT_KIND_STATELESS_SERVICE_INSTANCE>::CreateSPtr();
    case FABRIC_HEALTH_REPORT_KIND_SERVICE:
        return EntityHealthInformationSerializationTypeActivator<FABRIC_HEALTH_REPORT_KIND_SERVICE>::CreateSPtr();
    case FABRIC_HEALTH_REPORT_KIND_APPLICATION:
        return EntityHealthInformationSerializationTypeActivator<FABRIC_HEALTH_REPORT_KIND_APPLICATION>::CreateSPtr();
    case FABRIC_HEALTH_REPORT_KIND_DEPLOYED_APPLICATION:
        return EntityHealthInformationSerializationTypeActivator<FABRIC_HEALTH_REPORT_KIND_DEPLOYED_APPLICATION>::CreateSPtr();    
    case FABRIC_HEALTH_REPORT_KIND_DEPLOYED_SERVICE_PACKAGE:
        return EntityHealthInformationSerializationTypeActivator<FABRIC_HEALTH_REPORT_KIND_DEPLOYED_SERVICE_PACKAGE>::CreateSPtr();    
    default: 
        return std::make_shared<EntityHealthInformation>(FABRIC_HEALTH_REPORT_KIND_INVALID);
    }
}

Common::SfStatus EntityHealthInformation::GetTypeInformation(
    /* [out] */ Serialization::FabricTypeInformation & typeInformation) const
{
    typeInformation.buffer = reinterpret_cast<Serialization::UChar const *>(&kind_);
    typeInformation.length = sizeof(kind_);   
    return FabricSerializationStatus::Success;
}

void EntityHealthInformation::WriteTo(/* [in] */ TextWriter& writer, FormatOptions const &) const
{
    writer.Write("{0}: {1}", kind_, this->EntityId);
    if (this->EntityInstance != opensf::invalid_instance_id)
    {
        writer.Write(": {0}", this->EntityInstance);
    }
}

std::wstring EntityHealthInformation::ToString() const
{
    std::wstring result;
    StringWriter(result).Write(*this);
    return result;
}

Common::ErrorCode EntityHealthInformation::CheckAgainstInstance(
    FABRIC_INSTANCE_ID currentInstance, 
    bool isDeleteReport, 
    /* [out] */ bool & cleanPreviousReports) const
{
    if (this->EntityInstance == currentInstance)
    {
        // Accept report if it has same instance as the existing one.
        // For delete report, clean reports as the entity is deleted
        // Delete report can be accepted if instance is same as current, even for unknown
        cleanPreviousReports = isDeleteReport;
        return ErrorCode::Success();
    }
    else if (this->EntityInstance > currentInstance)
    {
        // New instance, previous reports are not applicable anymore
        cleanPreviousReports = true;
        return ErrorCode::Success();
    }
    else if (this->HasUnknownInstance())
    {
        if (isDeleteReport)
        {
            // Delete report can only be accepted if it has higher or equal instance
            return ErrorCode(ErrorCodeValue::InvalidArgument);
        }

        cleanPreviousReports = false;
        return ErrorCode::Success();
    }
    else
    {
        // Stale instance
        std::wstring errorMessage = wformatString("{0} {1}, {2}.", HMResource::GetResources().HealthStaleReportDueToInstance, this->EntityInstance, currentInstance);
        return ErrorCode(ErrorCodeValue::HealthStaleReport, std::move(errorMessage));
    }    
}
