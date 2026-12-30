// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ComRuntimeTypes.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Data;
using namespace Data::Interop;

HRESULT ConfigurationPackageChangeHandler::Create(
    Utilities::PartitionedReplicaId const & traceType,
    IFabricStatefulServicePartition* statefulServicePartition,
    IFabricPrimaryReplicator* fabricPrimaryReplicator,
    std::wstring const & configPackageName,
    std::wstring const & replicatorSettingsSectionName,
    std::wstring const & replicatorSecuritySectionName,
    KAllocator & allocator,
    ComPointer<IFabricConfigurationPackageChangeHandler>& result)
{
    ConfigurationPackageChangeHandler * pointer = _new(RELIABLECOLLECTIONRUNTIME_TAG, allocator) ConfigurationPackageChangeHandler(
        traceType,
        statefulServicePartition,
        fabricPrimaryReplicator,
        configPackageName,
        replicatorSettingsSectionName,
        replicatorSecuritySectionName);
    if (!pointer)
    {
        RCREventSource::Events->ExceptionError(
            traceType.TracePartitionId,
            traceType.ReplicaId,
            L"Failed to Create ConfigurationPackageChangeHandler due to insufficient memory in ConfigurationPackageChangeHandler::Create",
            Common::HResultValues::OutOfMemory);
        return Common::HResultValues::OutOfMemory;
    }

    result.SetAndAddRef(pointer);
    return S_OK;
}

void ConfigurationPackageChangeHandler::OnPackageAdded(
    IFabricCodePackageActivationContext *source,
    IFabricConfigurationPackage *configPackage)
{
    (void)source;

    HRESULT hr;
    Common::ScopedHeap heap;
    FABRIC_REPLICATOR_SETTINGS const * fabricReplicatorSettings = nullptr;
    ReplicatorConfigSettingsResult configSettingsResult;

    const FABRIC_CONFIGURATION_PACKAGE_DESCRIPTION * packageDescription = configPackage->get_Description();
    ASSERT_IF(NULL == packageDescription, "Unexpected configuration package description");

    RCREventSource::Events->ConfigurationPackageChangeHandlerEvent(
        TracePartitionId,
        ReplicaId,
        configPackageName_,
        packageDescription->Name);

    if (!Common::StringUtility::AreEqualCaseInsensitive(configPackageName_, packageDescription->Name))
    {
        // this config package does not contain replicator settings
        return;
    }

    IFabricTransactionalReplicator* fabricTransactionalReplicator = dynamic_cast<IFabricTransactionalReplicator*>(fabricPrimaryReplicator_.GetRawPointer());
    if (fabricTransactionalReplicator == nullptr)
    {
        RCREventSource::Events->ExceptionError(
            TracePartitionId,
            ReplicaId,
            L"ConfigurationPackageChangeHandler: Dynamic cast to IFabricTransactionalReplicator failed", 
            STATUS_OBJECT_TYPE_MISMATCH);
        statefulServicePartition_->ReportFault(FABRIC_FAULT_TYPE_TRANSIENT);
        return;
    }

    hr = LoadReplicatorSettingsFromConfigPackage(
        *PartitionedReplicaIdentifier,
        heap,
        configSettingsResult,
        configPackageName_,
        replicatorSettingsSectionName_,
        replicatorSecuritySectionName_,
        &fabricReplicatorSettings,
        nullptr,
        nullptr);

    if (FAILED(hr))
    {
        RCREventSource::Events->ConfigPackageLoadFailed(TracePartitionId, ReplicaId, configPackageName_, replicatorSettingsSectionName_, replicatorSecuritySectionName_, hr);
        statefulServicePartition_->ReportFault(FABRIC_FAULT_TYPE_TRANSIENT);
        return;
    }

    hr = fabricTransactionalReplicator->UpdateReplicatorSettings(fabricReplicatorSettings);
    if (FAILED(hr))
    {
        RCREventSource::Events->ExceptionError(
            TracePartitionId,
            ReplicaId,
            L"ConfigurationPackageChangeHandler: UpdateReplicatorSettings failed",
            hr);
        statefulServicePartition_->ReportFault(FABRIC_FAULT_TYPE_TRANSIENT);
        return;
    }
}

void ConfigurationPackageChangeHandler::OnPackageRemoved(
    IFabricCodePackageActivationContext *source,
    IFabricConfigurationPackage *configPackage)
{
    (void)source;
    (void)configPackage;
}

void ConfigurationPackageChangeHandler::OnPackageModified(
    IFabricCodePackageActivationContext *source,
    IFabricConfigurationPackage *previousConfigPackage,
    IFabricConfigurationPackage *configPackage)
{
    (void)previousConfigPackage;

    OnPackageAdded(source, configPackage);
}

ConfigurationPackageChangeHandler::ConfigurationPackageChangeHandler(
    Utilities::PartitionedReplicaId const & partitionedReplicaId,
    IFabricStatefulServicePartition* statefulServicePartition,
    IFabricPrimaryReplicator* fabricPrimaryReplicator,
    std::wstring const & configPackageName,
    std::wstring const & replicatorSettingsSectionName,
    std::wstring const & replicatorSecuritySectionName)
    : KObject()
    , KShared()
    , PartitionedReplicaTraceComponent(partitionedReplicaId)
    , configPackageName_(configPackageName)
    , replicatorSettingsSectionName_(replicatorSettingsSectionName)
    , replicatorSecuritySectionName_(replicatorSecuritySectionName)
{
    RCREventSource::Events->ConfigurationPackageChangeHandlerCtor(
        TracePartitionId,
        ReplicaId,
        reinterpret_cast<uintptr_t>(fabricPrimaryReplicator),
        configPackageName,
        replicatorSettingsSectionName,
        replicatorSecuritySectionName);
    fabricPrimaryReplicator_.SetAndAddRef(fabricPrimaryReplicator);
    statefulServicePartition_.SetAndAddRef(statefulServicePartition);
}

ConfigurationPackageChangeHandler::~ConfigurationPackageChangeHandler()
{
}
