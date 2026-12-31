// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FabricConstants.h"
#include "Common/Global.h"

import std;

using namespace Common;

GlobalWString FabricConstants::WindowsFabricAllowedUsersGroupName = make_global<std::wstring>(L"ServiceFabricAllowedUsers");
GlobalWString FabricConstants::WindowsFabricAllowedUsersGroupComment = make_global<std::wstring>(L"Members of this group are allowed to communicate with Service Fabric. Service Fabric service host processes must run under an account that is a member of this group.");
GlobalWString FabricConstants::WindowsFabricAdministratorsGroupName = make_global<std::wstring>(L"ServiceFabricAdministrators");
GlobalWString FabricConstants::WindowsFabricAdministratorsGroupComment = make_global<std::wstring>(L"Members of this group are allowed to administer a Service Fabric cluster.");


GlobalWString FabricConstants::FabricRegistryKeyPath = make_global<std::wstring>(L"Software\\Microsoft\\Service Fabric");
GlobalWString FabricConstants::FabricEtcConfigPath = make_global<std::wstring>(L"/etc/servicefabric/");
GlobalWString FabricConstants::FabricRootRegKeyName = make_global<std::wstring>(L"FabricRoot");
GlobalWString FabricConstants::FabricBinRootRegKeyName = make_global<std::wstring>(L"FabricBinRoot");
GlobalWString FabricConstants::FabricCodePathRegKeyName = make_global<std::wstring>(L"FabricCodePath");
GlobalWString FabricConstants::FabricDataRootRegKeyName = make_global<std::wstring>(L"FabricDataRoot");
GlobalWString FabricConstants::FabricLogRootRegKeyName = make_global<std::wstring>(L"FabricLogRoot");
GlobalWString FabricConstants::EnableCircularTraceSessionRegKeyName = make_global<std::wstring>(L"EnableCircularTraceSession");
GlobalWString FabricConstants::EnableUnsupportedPreviewFeaturesRegKeyName = make_global<std::wstring>(L"EnableUnsupportedPreviewFeatures");
GlobalWString FabricConstants::IsSFVolumeDiskServiceEnabledRegKeyName = make_global<std::wstring>(L"IsSFVolumeDiskServiceEnabled");
GlobalWString FabricConstants::UseFabricInstallerSvcKeyName = make_global<std::wstring>(L"UseFabricInstallerSvc");
GlobalWString FabricConstants::FabricHostServicePathRegKeyName = make_global<std::wstring>(L"FabricHostServicePath");
GlobalWString FabricConstants::UpdaterServicePathRegKeyName = make_global<std::wstring>(L"UpdaterServicePath");
#if defined(PLATFORM_UNIX)
GlobalWString FabricConstants::SfInstalledMobyRegKeyName = make_global<std::wstring>(L"SfInstalledMoby");
#endif

GlobalWString FabricConstants::AppsFolderName = make_global<std::wstring>(L"_App");
// Current cluster manifest name
GlobalWString FabricConstants::CurrentClusterManifestFileName = make_global<std::wstring>(L"ClusterManifest.current.xml");

GlobalWString FabricConstants::InfrastructureManifestFileName = make_global<std::wstring>(L"InfrastructureManifest.xml");
GlobalWString FabricConstants::TargetInformationFileName = make_global<std::wstring>(L"TargetInformation.xml");
GlobalWString FabricConstants::FabricFolderName = make_global<std::wstring>(L"Fabric");
GlobalWString FabricConstants::FabricDataFolderName = make_global<std::wstring>(L"Fabric.Data");
GlobalWString FabricConstants::FabricGatewayName = make_global<std::wstring>(L"FabricGateway.exe");;
GlobalWString FabricConstants::FabricApplicationGatewayName = make_global<std::wstring>(L"FabricApplicationGateway.exe");;

// Default Store locations
GlobalWString FabricConstants::DefaultFileConfigStoreLocation = make_global<std::wstring>(L"FabricConfig.cfg");
GlobalWString FabricConstants::DefaultPackageConfigStoreLocation = make_global<std::wstring>(L"Fabric.Package.Current.xml");
GlobalWString FabricConstants::DefaultSettingsConfigStoreLocation = make_global<std::wstring>(L"FabricHostSettings.xml");
GlobalWString FabricConstants::DefaultClientSettingsConfigStoreLocation = make_global<std::wstring>(L"FabricClientSettings.xml");

// Async File Read Constants
std::uint32_t FabricConstants::MaxFileSize = 1073741824;

// DnsService related constants
GlobalWString FabricConstants::FabricDnsServerIPAddressRegKeyName = make_global<std::wstring>(L"FabricDnsServerIPAddress");

// Isolated network constants
GlobalWString FabricConstants::FabricIsolatedNetworkInterfaceRegKeyName = make_global<std::wstring>(L"FabricIsolatedNetworkInterfaceName");