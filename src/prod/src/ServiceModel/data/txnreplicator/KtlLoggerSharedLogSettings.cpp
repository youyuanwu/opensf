// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/FormatHandler.h"
#include "Common/Global.h"
#include "Common/ScopedHeap.h"
#include "Common/StringLiteral.h"
#include "Common/StringResource.h"
#include "Common/StringUtility.h"
#include "Common/Win32Types.h"
#include "inc/resourceids.h"

import std;
import opensf.common.error;
import opensf.common.tracing;
import opensf.fabrictypes.internal;
import opensf.servicemodel.configstores;
import opensf.servicemodel.replication;

using namespace Common;
using namespace TxnReplicator;
using namespace ServiceModel;

GlobalWString const KtlLoggerSharedLogSettings::WindowsPathPrefix = make_global<std::wstring>(L"\\??\\");
GlobalWString const KtlLoggerSharedLogSettings::MockSharedLogPathForContainers = make_global<std::wstring>(L"X:\\mock_container_shared_log_path");
StringLiteral const TraceSource("KtlLoggerSharedLogSettings");

KtlLoggerSharedLogSettings::KtlLoggerSharedLogSettings()
    : containerPath_(L"")
    , containerId_(L"")
    , logSize_(0)
    , maximumNumberStreams_(0)
    , maximumRecordSize_(0)
    , createFlags_(0)
    , hashSharedLogIdFromPath_(false)
{
}

KtlLoggerSharedLogSettings::KtlLoggerSharedLogSettings(KtlLoggerSharedLogSettings const & other)
    : containerPath_(other.containerPath_)
    , containerId_(other.containerId_)
    , logSize_(other.logSize_)
    , maximumNumberStreams_(other.maximumNumberStreams_)
    , maximumRecordSize_(other.maximumRecordSize_)
    , createFlags_(other.createFlags_)
    , hashSharedLogIdFromPath_(other.hashSharedLogIdFromPath_)
{
}

ErrorCode KtlLoggerSharedLogSettings::FromPublicApi(
    /* [in] */ KTLLOGGER_SHARED_LOG_SETTINGS const & publicSettings,
    /* [out] */ KtlLoggerSharedLogSettingsUPtr & output)
{
    auto created = std::unique_ptr<KtlLoggerSharedLogSettings>(new KtlLoggerSharedLogSettings());

    TRY_PARSE_PUBLIC_STRING_OUT(publicSettings.ContainerPath, created->containerPath_, true) // AllowNull
    TRY_PARSE_PUBLIC_STRING_OUT(publicSettings.ContainerId, created->containerId_, true) // AllowNull

    created->logSize_ = publicSettings.LogSize;
    created->maximumNumberStreams_ = publicSettings.MaximumNumberStreams;
    created->maximumRecordSize_ = publicSettings.MaximumRecordSize;
    created->createFlags_ = publicSettings.CreateFlags;
    created->hashSharedLogIdFromPath_ = false; // for testing only

    return MoveIfValid(std::move(created), output);
}

Common::SfResult KtlLoggerSharedLogSettings::FromConfig(
    /* [in] */ Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
    /* [in] */ std::wstring const & configurationPackageName,
    /* [in] */ std::wstring const & sectionName,
    /* [out] */ IFabricSharedLogSettingsResult ** sharedLogSettingsResult)
{
    // Validate code package activation context is not null
    if (codePackageActivationContextCPtr.GetRawPointer() == nullptr)
    {
        Trace.WriteError(TraceSource, "CodePackageActivationContext is NULL");
        return ComUtility::OnPublicApiReturn(Common::HResultValues::ArgumentNull);
    }

    ComPointer<IFabricConfigurationPackage> configPackageCPtr;
    auto hr = codePackageActivationContextCPtr->GetConfigurationPackage(
        configurationPackageName.c_str(),
        configPackageCPtr.InitializationAddress());

    if (hr < 0)
    {
        Trace.WriteError(TraceSource, "Failed to load Settings configuration package - {0}, HRESULT = {1}", configurationPackageName, hr);
        return ComUtility::OnPublicApiReturn(hr);
    }
    else if (configPackageCPtr.GetRawPointer() == nullptr)
    {
        Trace.WriteError(TraceSource, "IFabricConfigurationPackage is NULL - {0}, HRESULT = {1}", configurationPackageName, hr);
        return ComUtility::OnPublicApiReturn(Common::HResultValues::ArgumentNull);
    }

    KtlLoggerSharedLogSettingsUPtr settings;
    hr = KtlLoggerSharedLogSettings::ReadFromConfigurationPackage(
        codePackageActivationContextCPtr,
        configPackageCPtr,
        sectionName,
        settings).ToHResult();

    if (hr == Common::HResultValues::Success)
    {
        ASSERT_IFNOT(settings, "SharedLog settings cannot be null if validation succeeded");
        auto settingsSptr = std::shared_ptr<KtlLoggerSharedLogSettings>(new KtlLoggerSharedLogSettings(*settings));
        auto isharedLogSettingsResult = RootedObjectPointer<Api::ISharedLogSettingsResult>(settingsSptr.get(), settingsSptr->CreateComponentRoot());
        auto comSharedLogSettingsResult = make_com<Api::ComSharedLogSettingsResult, IFabricSharedLogSettingsResult>(isharedLogSettingsResult);
        *sharedLogSettingsResult = comSharedLogSettingsResult.DetachNoRelease();
    }

    return ComUtility::OnPublicApiReturn(hr);
}

// Get sharedLog settings from configuration package after merging with cluster config settings
Common::ErrorCode KtlLoggerSharedLogSettings::ReadFromConfigurationPackage(
    /* [in] */ Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
    /* [in] */ Common::ComPointer<IFabricConfigurationPackage> configPackageCPtr,
    /* [in] */ std::wstring const & sectionName,
    /* [out] */ KtlLoggerSharedLogSettingsUPtr & output)
{
    ASSERT_IF(codePackageActivationContextCPtr.GetRawPointer() == nullptr, "activationContext is null");
    ASSERT_IF(configPackageCPtr.GetRawPointer() == nullptr, "configPackageCPtr is null");

    auto created = std::unique_ptr<KtlLoggerSharedLogSettings>(new KtlLoggerSharedLogSettings());
    KtlLoggerSharedLogSettings::GetDefaultSettingsFromClusterConfig(*created);
    KtlLoggerSharedLogSettings temp;

    bool hasValue = false;

    SLConfigValues configNames; // Dummy object used to retrieve key names of settings

    // ContainerId
    ErrorCode error = Parser::ReadSettingsValue(
        configPackageCPtr,
        sectionName,
        configNames.ContainerIdEntry.get_Key(),
        temp.containerId_,
        hasValue);

    if (!error.IsSuccess()) { return error; }
    if (hasValue) { created->containerId_ = temp.containerId_; }

    // ContainerPath
    error = Parser::ReadSettingsValue(
        configPackageCPtr,
        sectionName,
        configNames.ContainerPathEntry.get_Key(),
        temp.containerPath_,
        hasValue);

    if (!error.IsSuccess()) { return error; }
    if (hasValue) { created->containerPath_ = temp.containerPath_; }

    // CreateFlags
    error = Parser::ReadSettingsValue(
        configPackageCPtr,
        sectionName,
        configNames.CreateFlagsEntry.get_Key(),
        (int&)temp.createFlags_,
        hasValue);

    if (!error.IsSuccess()) { return error; }
    if (hasValue) { created->createFlags_ = temp.createFlags_; }

    // EnableHashSharedLogIdFromPath
    error = Parser::ReadSettingsValue(
        configPackageCPtr,
        sectionName,
        configNames.EnableHashSharedLogIdFromPathEntry.get_Key(),
        temp.hashSharedLogIdFromPath_,
        hasValue);

    if (!error.IsSuccess()) { return error; }
    if (hasValue) { created->hashSharedLogIdFromPath_ = temp.hashSharedLogIdFromPath_; }

    // LogSize
    error = Parser::ReadSettingsValue(
        configPackageCPtr,
        sectionName,
        configNames.LogSizeEntry.get_Key(),
        temp.logSize_,
        hasValue);

    if (!error.IsSuccess()) { return error; }
    if (hasValue) { created->logSize_ = temp.logSize_; }

    // MaximumNumberStreams
    error = Parser::ReadSettingsValue(
        configPackageCPtr,
        sectionName,
        configNames.MaximumNumberStreamsEntry.get_Key(),
        temp.maximumNumberStreams_,
        hasValue);

    if (!error.IsSuccess()) { return error; }
    if (hasValue) { created->maximumNumberStreams_ = temp.maximumNumberStreams_; }

    // MaxRecordSize
    error = Parser::ReadSettingsValue(
        configPackageCPtr,
        sectionName,
        configNames.MaximumRecordSizeEntry.get_Key(),
        temp.maximumRecordSize_,
        hasValue);

    if (!error.IsSuccess()) { return error; }
    if (hasValue) {	created->maximumRecordSize_ = temp.maximumRecordSize_; }

    return MoveIfValid(
        std::move(created),
        output);
}

void KtlLoggerSharedLogSettings::ToPublicApi(
    /* [in] */ ScopedHeap & heap,
    /* [out] */ KTLLOGGER_SHARED_LOG_SETTINGS & publicSettings) const
{
    publicSettings.ContainerPath = heap.AddString(containerPath_);
    publicSettings.ContainerId = heap.AddString(containerId_);
    publicSettings.LogSize = logSize_;
    publicSettings.MaximumNumberStreams = maximumNumberStreams_;
    publicSettings.MaximumRecordSize = maximumRecordSize_;
    publicSettings.CreateFlags = createFlags_;
    // publicSettings.HashSharedLogIdFromPath = hashSharedLogIdFromPath_; // for testing only
}

ErrorCode KtlLoggerSharedLogSettings::FromConfig(
    /* [in] */ SLConfigBase const & configBase,
    /* [out] */ KtlLoggerSharedLogSettingsUPtr & result)
{
    result = std::unique_ptr<KtlLoggerSharedLogSettings>(new KtlLoggerSharedLogSettings());

    SLConfigValues configValues;
    configBase.GetTransactionalReplicatorSharedLogSettingsStructValues(configValues);

    result->containerPath_ = configValues.ContainerPath;
    result->containerId_ = configValues.ContainerId;
    result->logSize_ = configValues.LogSize;
    result->maximumNumberStreams_ = configValues.MaximumNumberStreams;
    result->maximumRecordSize_ = configValues.MaximumRecordSize;
    result->createFlags_ = configValues.CreateFlags;
    result->hashSharedLogIdFromPath_ = configValues.EnableHashSharedLogIdFromPath;

    return ErrorCodeValue::Success;
}

ErrorCode KtlLoggerSharedLogSettings::CreateForSystemService(
    /* [in] */ SLConfigBase const & configBase,
    std::wstring const & workingDirectory,
    std::wstring const & sharedLogDirectory,
    std::wstring const & sharedLogFilename,
    Common::Guid const & logId,
    /* [out] */ KtlLoggerSharedLogSettingsUPtr & result)
{
    auto error = KtlLoggerSharedLogSettings::FromConfig(configBase, result);
    if (!error.IsSuccess()) { return error; }

    if (result->ContainerPath.empty())
    {
        std::wstring sharedLogPath;
        error = GetSharedLogFullPath(
            workingDirectory,
            sharedLogDirectory,
            sharedLogFilename,
            sharedLogPath);
        if (!error.IsSuccess()) { return error; }

        result->ContainerPath = sharedLogPath;

        if (result->EnableHashSharedLogIdFromPath)
        {
            result->ContainerId = Guid::Test_FromStringHashCode(result->ContainerPath).ToString();
        }
        else
        {
            result->ContainerId = logId.ToString();
        }
    }

    return ErrorCodeValue::Success;
}

void KtlLoggerSharedLogSettings::GetDefaultSettingsFromClusterConfig(
    KtlLoggerSharedLogSettings& settings)
{
    auto sharedLogId = ServiceModelConfig::GetConfig().SharedLogId;
    if (sharedLogId.empty())
    {
        sharedLogId = ServiceModelConfig::GetConfig().DefaultApplicationSharedLogId;
    }

    settings.containerId_ = sharedLogId;
    settings.containerPath_ = L"";
    settings.logSize_ = static_cast<std::int64_t>(ServiceModelConfig::GetConfig().SharedLogSizeInMB) * 1024 * 1024;
    settings.maximumNumberStreams_ = ServiceModelConfig::GetConfig().SharedLogNumberStreams;
    settings.maximumRecordSize_ = ServiceModelConfig::GetConfig().SharedLogMaximumRecordSizeInKB;
    settings.createFlags_ = ServiceModelConfig::GetConfig().SharedLogCreateFlags;
}

Api::ISharedLogSettingsResultPtr KtlLoggerSharedLogSettings::GetDefaultReliableServiceSettings()
{
    auto settings = std::shared_ptr<KtlLoggerSharedLogSettings>(new KtlLoggerSharedLogSettings());
    KtlLoggerSharedLogSettings::GetDefaultSettingsFromClusterConfig(*settings);

    return RootedObjectPointer<Api::ISharedLogSettingsResult>(settings.get(), settings->CreateComponentRoot());
}

Api::ISharedLogSettingsResultPtr KtlLoggerSharedLogSettings::GetKeyValueStoreReplicaDefaultSettings(
    std::wstring const & workingDirectory,
    std::wstring const & sharedLogDirectory,
    std::wstring const & sharedLogFilename,
    Guid const & sharedLogGuid)
{
    //
    // sharedLogGuid will be non-empty for managed KVS system services (i.e. FabricUS)
    //
    bool isSystemService = (sharedLogGuid != Guid::Empty());

    std::wstring sharedLogPath;
    auto error = GetSharedLogFullPath(
        workingDirectory,
        sharedLogDirectory,
        sharedLogFilename,
        sharedLogPath);

    if (!isSystemService && error.IsError(ErrorCodeValue::FabricDataRootNotFound))
    {
        // Fabric data root environment variable will not be available for user services from inside a container.
        // As long as we set the shared log ID to DefaultApplicationSharedLogId, then the underlying KTL logger
        // will look up the path associated with this ID. This should match the DefaultApplicationSharedLogId
        // in KtlLogger\Constants.cpp and result in using Fabric data root in Windows, node working directory in Linux.
        //
        sharedLogPath = *MockSharedLogPathForContainers;
        error = ErrorCodeValue::Success;
    }
    else
    {
        ASSERT_IFNOT(error.IsSuccess(), "GetSharedLogFullPath for KTL shared log settings failed: error={0}", error);
    }

    auto settings = std::shared_ptr<KtlLoggerSharedLogSettings>(new KtlLoggerSharedLogSettings());

    if (isSystemService)
    {
        settings->containerId_ = sharedLogGuid.ToString();
        settings->logSize_ = KvsSystemServiceConfig::GetConfig().LogSize;
        settings->maximumNumberStreams_ = KvsSystemServiceConfig::GetConfig().MaximumNumberStreams;
        settings->maximumRecordSize_ = KvsSystemServiceConfig::GetConfig().MaximumRecordSize;
        settings->createFlags_ = KvsSystemServiceConfig::GetConfig().CreateFlags;
    }
    else
    {
        KtlLoggerSharedLogSettings::GetDefaultSettingsFromClusterConfig(*settings);
    }
    settings->containerPath_ = sharedLogPath;

    return RootedObjectPointer<Api::ISharedLogSettingsResult>(settings.get(), settings->CreateComponentRoot());
}

ErrorCode KtlLoggerSharedLogSettings::GetSharedLogFullPath(
    std::wstring const & workingDirectory,
    std::wstring const & sharedLogDirectory,
    std::wstring const & sharedLogFilename,
    /* [out] */ std::wstring & sharedLogPath)
{
#if !defined(PLATFORM_UNIX)
        static_cast<void>(workingDirectory);

        std::wstring fabricDataRoot;
        auto error = FabricEnvironment::GetFabricDataRoot(fabricDataRoot);
        if (!error.IsSuccess()) { return error; }

        sharedLogPath = fabricDataRoot;
#else
        ErrorCode error(ErrorCodeValue::Success);
        sharedLogPath = workingDirectory;
#endif

    if (sharedLogDirectory.empty() && sharedLogFilename.empty())
    {
        Path::CombineInPlace(sharedLogPath, ServiceModelConfig::GetConfig().DefaultApplicationSharedLogSubdirectory);
        Path::CombineInPlace(sharedLogPath, ServiceModelConfig::GetConfig().DefaultApplicationSharedLogFileName);
    }
    else
    {
        Path::CombineInPlace(sharedLogPath, sharedLogDirectory);
        Path::CombineInPlace(sharedLogPath, sharedLogFilename);
    }

#if !defined(PLATFORM_UNIX) 
    // KTL log open will fail with -1073741767 if WindowsPathPrefix isn't included.
    //
    if (sharedLogPath.find(*WindowsPathPrefix) != 0)
    {
        sharedLogPath = wformatString("{0}{1}", *WindowsPathPrefix, sharedLogPath);
    }
#endif

    return error;
}

void KtlLoggerSharedLogSettings::WriteTo(TextWriter& w, FormatOptions const &) const
{
    w.Write(
        "[path={0} id={1} logSize={2} maxStreams={3} maxRecordSize={4} createFlags={5} hashLogId={6}]",
        containerPath_,
        containerId_,
        logSize_,
        maximumNumberStreams_,
        maximumRecordSize_,
        createFlags_,
        hashSharedLogIdFromPath_);
}

std::wstring KtlLoggerSharedLogSettings::get_ContainerPath() const
{
    return containerPath_;
}

void KtlLoggerSharedLogSettings::set_ContainerPath(std::wstring const & value)
{
    containerPath_ = value;
}

std::wstring KtlLoggerSharedLogSettings::get_ContainerId() const
{
    return containerId_;
}

void KtlLoggerSharedLogSettings::set_ContainerId(std::wstring const & value)
{
    containerId_ = value;
}

std::int64_t KtlLoggerSharedLogSettings::get_LogSize() const
{
    return logSize_;
}

int KtlLoggerSharedLogSettings::get_MaximumNumberStreams() const
{
    return maximumNumberStreams_;
}

int KtlLoggerSharedLogSettings::get_MaximumRecordSize() const
{
    return maximumRecordSize_;
}

unsigned int KtlLoggerSharedLogSettings::get_CreateFlags() const
{
    return createFlags_;
}

bool KtlLoggerSharedLogSettings::get_EnableHashSharedLogIdFromPath() const
{
    return hashSharedLogIdFromPath_;
}

ErrorCode KtlLoggerSharedLogSettings::MoveIfValid(
    /* [in] */ KtlLoggerSharedLogSettingsUPtr && toBeValidated,
    /* [in] */ KtlLoggerSharedLogSettingsUPtr & output)
{   
    output = std::move(toBeValidated);
    return ErrorCode();
}
