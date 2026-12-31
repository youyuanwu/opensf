// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FormatHandler.h"
#include "Common/ScopedHeap.h"
#include "Common/StringLiteral.h"
#include "Common/Win32Types.h"

import std;
import opensf.common.error;
import opensf.common.tracing;
import opensf.fabrictypes.internal;
import opensf.servicemodel.replication;
import opensf.servicemodel.security;

namespace SecuritySettingsNames
{
    std::wstring const CredentialType = L"CredentialType";

    std::wstring const AllowedCommonNames = L"AllowedCommonNames";
    std::wstring const IssuerThumbprints = L"IssuerThumbprints";
    std::wstring const RemoteCertThumbprints = L"RemoteCertThumbprints";
    std::wstring const FindType = L"FindType";
    std::wstring const FindValue = L"FindValue";
    std::wstring const FindValueSecondary = L"FindValueSecondary";
    std::wstring const StoreLocation = L"StoreLocation";
    std::wstring const StoreName = L"StoreName";
    std::wstring const ProtectionLevel = L"ProtectionLevel";

    // Kerberos transport security settings:
    std::wstring const ServicePrincipalName = L"ServicePrincipalName"; // Service principal name of all replication listeners for this service group
    std::wstring const WindowsIdentities = L"WindowsIdentities"; // Used to authorize incoming replication connections for this service group

    std::wstring const ApplicationIssuerStorePrefix = L"ApplicationIssuerStore/";
}

using namespace Common;
using namespace Transport;
using namespace ServiceModel;
    
StringLiteral const TraceType("SecurityCredentialsResult");

ComSecurityCredentialsResult::ComSecurityCredentialsResult(SecuritySettings const & value)
    : ComUnknownBase()
    , heap_()
    , credentials_()
{
    credentials_ = heap_.AddItem<FABRIC_SECURITY_CREDENTIALS>();
    value.ToPublicApi(heap_, *credentials_);
}

ComSecurityCredentialsResult::~ComSecurityCredentialsResult()
{
}

const FABRIC_SECURITY_CREDENTIALS * ComSecurityCredentialsResult::get_SecurityCredentials(void)
{
    return credentials_.GetRawPointer();
}


Common::SfResult ComSecurityCredentialsResult::ReturnSecurityCredentialsResult(
    SecuritySettings && settings,
    IFabricSecurityCredentialsResult ** value)
{
    ComPointer<IFabricSecurityCredentialsResult> securityCredentialsResult = make_com<ComSecurityCredentialsResult, IFabricSecurityCredentialsResult>(settings);
    *value = securityCredentialsResult.DetachNoRelease();
    return ComUtility::OnPublicApiReturn(Common::HResultValues::Success);
}

Common::SfResult ComSecurityCredentialsResult::FromConfig(
    /* [in] */ ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
    /* [in] */ std::wstring const & configurationPackageName,
    /* [in] */ std::wstring const & sectionName,
    /* [out] */ IFabricSecurityCredentialsResult ** securityCredentialsResult)
{
    // Validate code package activation context is not null
    if (codePackageActivationContextCPtr.GetRawPointer() == nullptr)
    {
        WriteError(TraceType, "CodePackageActivationContext is NULL");
        return ComUtility::OnPublicApiReturn(Common::HResultValues::ArgumentNull);
    }
    
    ComPointer<IFabricConfigurationPackage> configPackageCPtr;
    auto hr = codePackageActivationContextCPtr->GetConfigurationPackage(configurationPackageName.c_str(), configPackageCPtr.InitializationAddress());

    // Validate the configuration package exists
    if (hr != Common::HResultValues::Success ||
        configPackageCPtr.GetRawPointer() == nullptr)
    {
        WriteError(TraceType, "Failed to load configuration package - {0}, HRESULT = {1}", configurationPackageName, hr);
        return ComUtility::OnPublicApiReturn(hr);
    }

    std::wstring credentialType;
    std::wstring allowedCommonNames;
    std::wstring findType;
    std::wstring findValue;
    std::wstring findValueSecondary;
    std::wstring storeLocation;
    std::wstring storeName;
    std::wstring protectionLevel;

    // credential type
    bool hasValue = false;
    ErrorCode error = Parser::ReadSettingsValue(configPackageCPtr, sectionName, SecuritySettingsNames::CredentialType, credentialType, hasValue);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }

    // allowed common names
    hasValue = false;
    error = Parser::ReadSettingsValue(configPackageCPtr, sectionName, SecuritySettingsNames::AllowedCommonNames, allowedCommonNames, hasValue);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }

    std::wstring issuerThumbprints;
    hasValue = false;
    error = Parser::ReadSettingsValue(configPackageCPtr, sectionName, SecuritySettingsNames::IssuerThumbprints, issuerThumbprints, hasValue);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }

    std::wstring remoteCertThumbprints;
    hasValue = false;
    error = Parser::ReadSettingsValue(configPackageCPtr, sectionName, SecuritySettingsNames::RemoteCertThumbprints, remoteCertThumbprints, hasValue);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }

    // issuer store entries
    ComPointer<IFabricConfigurationPackage2> configPackage2CPtr;
    hr = configPackageCPtr->QueryInterface(
        IID_IFabricConfigurationPackage2,
        configPackage2CPtr.VoidInitializationAddress());
    if (hr != Common::HResultValues::Success)
    {
        WriteError(TraceType, "Failed to load configuration package for IFabricConfigurationPackage2 - {0}, HRESULT = {1}", configurationPackageName, hr);
        return ComUtility::OnPublicApiReturn(hr);
    }
    Common::StringMap issuerStores;
    error = Parser::ReadSettingsValue(configPackage2CPtr, sectionName, SecuritySettingsNames::ApplicationIssuerStorePrefix, issuerStores, hasValue);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }

    // find type
    hasValue = false;
    error = Parser::ReadSettingsValue(configPackageCPtr, sectionName, SecuritySettingsNames::FindType, findType, hasValue);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }

    // find value
    hasValue = false;
    error = Parser::ReadSettingsValue(configPackageCPtr, sectionName, SecuritySettingsNames::FindValue, findValue, hasValue);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }

    // find value secondary
    hasValue = false;
    error = Parser::ReadSettingsValue(configPackageCPtr, sectionName, SecuritySettingsNames::FindValueSecondary, findValueSecondary, hasValue);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }

    // store location
    hasValue = false;
    error = Parser::ReadSettingsValue(configPackageCPtr, sectionName, SecuritySettingsNames::StoreLocation, storeLocation, hasValue);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }

    // store name
    hasValue = false;
    error = Parser::ReadSettingsValue(configPackageCPtr, sectionName, SecuritySettingsNames::StoreName, storeName, hasValue);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }

    // protection level
    hasValue = false;
    error = Parser::ReadSettingsValue(configPackageCPtr, sectionName, SecuritySettingsNames::ProtectionLevel, protectionLevel, hasValue);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }

    // service principal name
    std::wstring servicePrincipalName;
    error = Parser::ReadSettingsValue(configPackageCPtr, sectionName, SecuritySettingsNames::ServicePrincipalName, servicePrincipalName, hasValue);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }

    // Windows identity list of all replicas
    std::wstring windowsIdentities;
    error = Parser::ReadSettingsValue(configPackageCPtr, sectionName, SecuritySettingsNames::WindowsIdentities, windowsIdentities, hasValue);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }

    SecuritySettings localSecuritySettings;

    error = SecuritySettings::FromConfiguration(
        credentialType,
        storeName,
        storeLocation,
        findType,
        findValue,
        findValueSecondary,
        protectionLevel,
        remoteCertThumbprints,
        SecurityConfig::X509NameMap(), // todo, add support X509Name config section in app config
        SecurityConfig::IssuerStoreKeyValueMap::Parse(issuerStores),
        allowedCommonNames,
        issuerThumbprints,
        servicePrincipalName,
        windowsIdentities,
        localSecuritySettings);

    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }
    else
    {
        return ComSecurityCredentialsResult::ReturnSecurityCredentialsResult(std::move(localSecuritySettings), securityCredentialsResult);
    }
}
 
Common::SfResult ComSecurityCredentialsResult::ClusterSecuritySettingsFromConfig(
    /* [out] */ IFabricSecurityCredentialsResult ** securityCredentialsResult)
{
    SecurityConfig & securityConfig = SecurityConfig::GetConfig();  
    FabricNodeConfigSPtr config_ = std::make_shared<FabricNodeConfig>();
    SecuritySettings clusterSecuritySettings;
    ErrorCode error = SecuritySettings::FromConfiguration(
        securityConfig.get_ClusterCredentialType(),
        config_->ClusterX509StoreName,
        wformatString(X509StoreLocation::LocalMachine),
        config_->ClusterX509FindType,
        config_->ClusterX509FindValue,
        config_->ClusterX509FindValueSecondary,
        securityConfig.get_ClusterProtectionLevel(),
        securityConfig.get_ClusterCertThumbprints(),
        securityConfig.get_ClusterX509Names(),
        securityConfig.get_ClusterCertificateIssuerStores(),
        securityConfig.get_ClusterAllowedCommonNames(),
        securityConfig.get_ClusterCertIssuers(),
        securityConfig.get_ClusterSpn(),
        securityConfig.get_ClusterIdentities(),
        clusterSecuritySettings);

    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }
    else
    {
        return ComSecurityCredentialsResult::ReturnSecurityCredentialsResult(std::move(clusterSecuritySettings), securityCredentialsResult);
    }
}

