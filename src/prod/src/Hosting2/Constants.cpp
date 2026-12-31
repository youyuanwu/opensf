// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Hosting2/Constants.h"
#include "Common/Global.h"
#include "Common/StringLiteral.h"
#include "Common/TimeSpan.h"

import std;

using namespace Common;
using namespace Hosting2;



GlobalWString Constants::AdhocApplicationTypeName = make_global<std::wstring>(L"AdhocApplicationType");
GlobalWString Constants::AdhocApplicationId = make_global<std::wstring>(L"");
GlobalWString Constants::DockerProcessIdFileDirectory = make_global<std::wstring>(L"_sf_docker_pid");
GlobalWString Constants::DockerProcessFile = make_global<std::wstring>(L"sfdocker.pid");
GlobalWString Constants::DockerLogDirectory = make_global<std::wstring>(L"_sf_docker_logs");
GlobalWString Constants::SharedApplicationFolderName = make_global<std::wstring>(L"shared");
GlobalWString Constants::SecurityPrincipalIdentifier = make_global<std::wstring>(L"WinFabPrincipal");
GlobalWString Constants::ImplicitTypeHostName = make_global<std::wstring>(L"FabricTypeHost.exe");
GlobalWString Constants::ImplicitTypeHostCodePackageName = make_global<std::wstring>(L"FabricTypeHost-DF95B56E-29EE-4418-B124-061740D7282C");
GlobalWString Constants::BlockStoreServiceCodePackageName = make_global<std::wstring>(L"BlockstoreServiceHost-DF95B56E-29EE-4418-B124-061740D7282C");
GlobalWString Constants::EndpointConfiguration_FilteringEngineProviderName = make_global<std::wstring>(L"fabric_filter_provider");
GlobalWString Constants::EndpointConfiguration_FilteringEngineBlockAllFilterName = make_global<std::wstring>(L"fabric_filter_blockall");
GlobalWString Constants::EndpointConfiguration_FilteringEnginePortFilterName = make_global<std::wstring>(L"fabric_filter_allowed_port");
GlobalWString Constants::CtrlCSenderExeName = make_global<std::wstring>(L"CtrlCSender.exe");
GlobalWString Constants::SharedFolderName = make_global<std::wstring>(L"__shared");
GlobalWString Constants::DebugProcessIdParameter = make_global<std::wstring>(L"[ProcessId]");
GlobalWString Constants::DebugThreadIdParameter = make_global<std::wstring>(L"[ThreadId]");

//used for hosts that should be members of windows fabric administrator group
GlobalWString Constants::WindowsFabricAdministratorsGroupAllowedUser = make_global<std::wstring>(L"WindowsFabricAdministratorsGroupAllowedUser_4294967295");
GlobalWString Constants::DockerTempDirName = make_global<std::wstring>(L"_sf_docker_temp");
GlobalWString Constants::EnvironmentVariable::RuntimeConnectionAddress = make_global<std::wstring>(L"Fabric_RuntimeConnectionAddress");
GlobalWString Constants::EnvironmentVariable::RuntimeSslConnectionAddress = make_global<std::wstring>(L"Fabric_RuntimeSslConnectionAddress");
GlobalWString Constants::EnvironmentVariable::RuntimeSslConnectionCertKey= make_global<std::wstring>(L"Fabric_RuntimeSslConnectionCertKey");
GlobalWString Constants::EnvironmentVariable::RuntimeSslConnectionCertEncodedBytes = make_global<std::wstring>(L"Fabric_RuntimeSslConnectionCertEncodedBytes");
GlobalWString Constants::EnvironmentVariable::RuntimeSslConnectionCertKeyFilePath = make_global<std::wstring>(L"Fabric_RuntimeSslConnectionCertKeyFilePath");
GlobalWString Constants::EnvironmentVariable::RuntimeSslConnectionCertFilePath = make_global<std::wstring>(L"Fabric_RuntimeSslConnectionCertFilePath");
GlobalWString Constants::EnvironmentVariable::RuntimeConnectionUseSsl = make_global<std::wstring>(L"Fabric_RuntimeConnectionUseSsl");
GlobalWString Constants::EnvironmentVariable::RuntimeSslConnectionCertThumbprint = make_global<std::wstring>(L"Fabric_RuntimeSslConnectionCertThumbprint");
GlobalWString Constants::EnvironmentVariable::NodeId = make_global<std::wstring>(L"Fabric_NodeId");
GlobalWString Constants::EnvironmentVariable::NodeName = make_global<std::wstring>(L"Fabric_NodeName");
GlobalWString Constants::EnvironmentVariable::NodeIPAddressOrFQDN = make_global<std::wstring>(L"Fabric_NodeIPOrFQDN");
GlobalWString Constants::EnvironmentVariable::EndpointPrefix = make_global<std::wstring>(L"Fabric_Endpoint_");
GlobalWString Constants::EnvironmentVariable::EndpointIPAddressOrFQDNPrefix = make_global<std::wstring>(L"Fabric_Endpoint_IPOrFQDN_");
GlobalWString Constants::EnvironmentVariable::FoldersPrefix = make_global<std::wstring>(L"Fabric_Folder_");
GlobalWString Constants::EnvironmentVariable::ContainerName = make_global<std::wstring>(L"Fabric_ContainerName");
GlobalWString Constants::EnvironmentVariable::ServiceName = make_global<std::wstring>(L"Fabric_ServiceName");
GlobalWString Constants::EnvironmentVariable::PartitionId = make_global<std::wstring>(L"Fabric_PartitionId");
GlobalWString Constants::EnvironmentVariable::TempDir = make_global<std::wstring>(L"TMP");
GlobalWString Constants::EnvironmentVariable::DockerTempDir = make_global<std::wstring>(L"DOCKER_TMPDIR");
GlobalWString Constants::WellKnownValueDelimiter = make_global<std::wstring>(L"@");
GlobalWString Constants::WellKnownPartitionIdFormat = make_global<std::wstring>(L"@PartitionId@");
GlobalWString Constants::WellKnownServiceNameFormat = make_global<std::wstring>(L"@ServiceName@");
GlobalWString Constants::WellKnownApplicationNameFormat = make_global<std::wstring>(L"@ApplicationName@");
GlobalWString Constants::EnvironmentVariable::Epoch = make_global<std::wstring>(L"Fabric_Epoch");
GlobalWString Constants::EnvironmentVariable::ReplicaName = make_global<std::wstring>(L"Fabric_ReplicaName");

StringLiteral Constants::FabricUpgrade::MSIExecCommand = "msiexec /i \"{0}\" /l*v \"{1}\" /q IACCEPTEULA=Yes";
StringLiteral Constants::FabricUpgrade::DISMExecCommand = "DISM.exe /Online /Add-Package /PackagePath:\"{0}\"  /Quiet /LogPath:\"{1}\"";
StringLiteral Constants::FabricUpgrade::DISMExecUnInstallCommand = "DISM.exe /Online /Remove-Package /PackagePath:\"{0}\"  /Quiet /LogPath:\"{1}\"";

GlobalWString Constants::FabricUpgrade::StartFabricHostServiceCommand = make_global<std::wstring>(L"net start FabricHostSvc");
GlobalWString Constants::FabricUpgrade::StopFabricHostServiceCommand = make_global<std::wstring>(L"net stop FabricHostSvc");
StringLiteral Constants::FabricUpgrade::TargetInformationXmlContent =
    "<?xml version=\"1.0\" ?>\n"
    "<TargetInformation xmlns=\"http://schemas.microsoft.com/2011/01/fabric\" xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">\n{0}\n{1}\n</TargetInformation>";
StringLiteral Constants::FabricUpgrade::CurrentInstallationElement = "<CurrentInstallation InstanceId=\"{0}\" TargetVersion=\"{1}\" ClusterManifestLocation=\"{2}\" MSILocation=\"{3}\" NodeName=\"{4}\"/>";
StringLiteral Constants::FabricUpgrade::TargetInstallationElement = "<TargetInstallation InstanceId=\"{0}\" TargetVersion=\"{1}\" ClusterManifestLocation=\"{2}\" MSILocation=\"{3}\" NodeName=\"{4}\"/>";
StringLiteral Constants::FabricUpgrade::CurrentInstallationElementForXCopy = "<CurrentInstallation TargetVersion=\"{1}\" InstanceId=\"{0}\" ClusterManifestLocation=\"{2}\" MSILocation=\"{3}\" NodeName=\"{4}\" UpgradeEntryPointExe=\"{5}\" UpgradeEntryPointExeParameters=\"{6}\" UndoUpgradeEntryPointExe=\"{7}\" UndoUpgradeEntryPointExeParameters=\"{8}\"/>";
StringLiteral Constants::FabricUpgrade::TargetInstallationElementForXCopy = "<TargetInstallation TargetVersion=\"{1}\" InstanceId=\"{0}\" ClusterManifestLocation=\"{2}\" MSILocation=\"{3}\" NodeName=\"{4}\" UpgradeEntryPointExe=\"{5}\" UpgradeEntryPointExeParameters=\"{6}\" UndoUpgradeEntryPointExe=\"{7}\" UndoUpgradeEntryPointExeParameters=\"{8}\"/>";
GlobalWString Constants::FabricUpgrade::TargetInformationFileName = make_global<std::wstring>(L"TargetInformation.xml");
GlobalWString Constants::FabricUpgrade::FabricInstallerServiceDirectoryName = make_global<std::wstring>(L"FabricInstallerService.Code");
GlobalWString Constants::FabricUpgrade::FabricInstallerServiceExeName = make_global<std::wstring>(L"FabricInstallerService.exe");
GlobalWString Constants::FabricUpgrade::FabricInstallerServiceName = make_global<std::wstring>(L"FabricInstallerSvc");
GlobalWString Constants::FabricUpgrade::FabricInstallerServiceDisplayName = make_global<std::wstring>(L"Service Fabric Installer Service");
GlobalWString Constants::FabricUpgrade::FabricInstallerServiceDescription = make_global<std::wstring>(L"Performs reliable code upgrades for Service Fabric.");
GlobalWString Constants::FabricUpgrade::FabricWindowsUpdateContainedFile = make_global<std::wstring>(L"update.mum");
int const Constants::FabricUpgrade::FabricInstallerServiceDelayInSecondsBeforeRestart = 5;
int const Constants::FabricUpgrade::FabricUpgradeFailureCountResetPeriodInDays = 1;
StringLiteral Constants::FabricUpgrade::ErrorMessageFormat = "{0}, ErrorCode:{1}";

#if defined(PLATFORM_UNIX)
GlobalWString Constants::FabricUpgrade::LinuxPackageInstallerScriptFileName = make_global<std::wstring>(L"startservicefabricupdater.sh");
GlobalWString Constants::FabricUpgrade::LinuxUpgradeScriptFileName = make_global<std::wstring>(L"doupgrade.sh");
GlobalWString Constants::FabricUpgrade::LinuxUpgradeScriptMetaFileNameFormat = make_global<std::wstring>(L"meta_doupgrade.v{0}.sh");
const std::uint32_t Constants::FabricUpgrade::LinuxUpgradeScript_RollbackCutoffVersion = 2;
GlobalWString Constants::FabricUpgrade::LinuxUpgradeMetadataDirectoryName = make_global<std::wstring>(L"meta");
GlobalString Constants::FabricUpgrade::MetaPayloadDefaultExtractPath = make_global<std::string>("/tmp/servicefabric.metapayloadout");

GlobalWString Constants::FabricDeployer::ExeName = make_global<std::wstring>(L"FabricDeployer.sh");

// TODO: figure out why passing in quotes in the arg is causing failure in Linux. We need to support spaces in paths
StringLiteral Constants::FabricDeployer::ConfigUpgradeArguments = "/operation:Update /cm:{0} /targetVersion:{1} /instanceId:{2} /nodeName:{3} /error:{4}";
StringLiteral Constants::FabricDeployer::InstanceIdOnlyUpgradeArguments = "/operation:UpdateInstanceId /targetVersion:{0} /instanceId:{1} /nodeName:{2} /error:{3}";
StringLiteral Constants::FabricDeployer::ValidateAndAnalyzeArguments = "/operation:Validate /cm:{0} /nodeName:{1} /nodeTypeName:{2} /output:\"{3}\" /error:{4}";

const std::uint32_t Constants::FabricDeployer::ExitCode_RestartRequired = 256;
const std::uint32_t Constants::FabricDeployer::ExitCode_RestartNotRequired = 512;
#else

#if !DotNetCoreClrIOT
GlobalWString Constants::FabricDeployer::ExeName = make_global<std::wstring>(L"FabricDeployer.exe");
#else
GlobalWString Constants::FabricDeployer::ExeName = make_global<std::wstring>(L"FabricDeployer.bat");
#endif

StringLiteral Constants::FabricDeployer::ConfigUpgradeArguments = "/operation:Update /cm:\"{0}\" /targetVersion:{1} /instanceId:{2} /nodeName:{3} /error:\"{4}\"";
StringLiteral Constants::FabricDeployer::InstanceIdOnlyUpgradeArguments = "/operation:UpdateInstanceId /targetVersion:{0} /instanceId:{1} /nodeName:{2} /error:\"{3}\"";
StringLiteral Constants::FabricDeployer::ValidateAndAnalyzeArguments = "/operation:Validate /cm:\"{0}\" /nodeName:{1} /nodeTypeName:\"{2}\" /output:\"{3}\" /error:\"{4}\"";

const std::uint32_t Constants::FabricDeployer::ExitCode_RestartRequired = 1;
const std::uint32_t Constants::FabricDeployer::ExitCode_RestartNotRequired = 2;
#endif


GlobalWString Constants::FabricSetup::ExeName = make_global<std::wstring>(L"FabricSetup.exe");
GlobalWString Constants::FabricSetup::InstallArguments = make_global<std::wstring>(L"/operation:addnodestate");
GlobalWString Constants::FabricSetup::UpgradeArguments = make_global<std::wstring>(L"/operation:upgrade");
GlobalWString Constants::FabricSetup::UndoUpgradeArguments = make_global<std::wstring>(L"/operation:undoupgrade");
GlobalWString Constants::FabricSetup::RelativePathToFabricHost = make_global<std::wstring>(L"\\Fabric\\Fabric.Code");
TimeSpan const Constants::FabricSetup::TimeoutInterval = TimeSpan::FromMinutes(5);

//
// Container label key names/values. These names must match with key names specified
// in ConfigHelper.cs file under src/Managed/FabricCAS folder.
//
std::wstring const Constants::ContainerLabels::ApplicationNameLabelKeyName = L"ApplicationName";
std::wstring const Constants::ContainerLabels::ApplicationIdLabelKeyName = L"ApplicationId";
std::wstring const Constants::ContainerLabels::DigestedApplicationNameLabelKeyName = L"DigestedApplicationName";
std::wstring const Constants::ContainerLabels::ServiceNameLabelKeyName = L"ServiceName";
std::wstring const Constants::ContainerLabels::SimpleApplicationNameLabelKeyName = L"SimpleApplicationName";
std::wstring const Constants::ContainerLabels::CodePackageNameLabelKeyName = L"CodePackageName";
std::wstring const Constants::ContainerLabels::CodePackageInstanceLabelKeyName = L"CodePackageInstance";
std::wstring const Constants::ContainerLabels::PartitionIdLabelKeyName = L"PartitionId";
std::wstring const Constants::ContainerLabels::ServicePackageActivationIdLabelKeyName = L"ServicePackageActivationId";
std::wstring const Constants::ContainerLabels::PlatformLabelKeyName = L"Platform";
std::wstring const Constants::ContainerLabels::PlatformLabelKeyValue = L"ServiceFabric";
std::wstring const Constants::ContainerLabels::LogBasePathKeyName = L"LogRootPath";
std::wstring const Constants::ContainerLabels::SrppQueryFilterLabelKeyName = L"ServiceName_CodePackageName_PartitionId";
std::wstring const Constants::ContainerLabels::MrppQueryFilterLabelKeyName = L"ServiceName_CodePackageName_ApplicationId";

// In filtering engine we add block all filter with weight = 1, all the other filters which enable the port allocation have higher weight
// This enables a service to open only specific ports.
const std::uint64_t Constants::EndpointConfiguration_FilteringEngineBlockAllFilterWeight = 1;
// Default enum size for going thru the BFE rules
const std::uint32_t Constants::EndpointConfiguration_FilteringEngineEnumSize = 50;

const std::size_t Constants::ApplicationHostTraceIdMaxLength = 1024;

// When using docker we translate cores to nano cpus so that 10^9 of nano cpus = 1 core
const std::int64_t Constants::DockerNanoCpuMultiplier = 1000000000;

std::wstring const Constants::ActivatorConfigFileName = L"FabricHostSettings.xml";

std::wstring const Constants::ConfigSectionName = L"FabricActivatorService";
std::wstring const Constants::PrivateObjectNamespaceAlias = L"WindowsFabricObjectPrivateNamespace-{0FC73FB6-F925-4340-A1C1-4425BCB56B31}";

std::wstring const Constants::FabricContainerActivatorServiceName = L"FabricContainerActivatorService";
std::wstring const Constants::FabricServiceName = L"Fabric";

#if defined(PLATFORM_UNIX)
std::wstring const Constants::FabricContainerActivatorServiceExeName = L"FabricCAS.sh";
#elif DotNetCoreClrIOT
std::wstring const Constants::FabricContainerActivatorServiceExeName = L"FabricCAS.bat";
#else
std::wstring const Constants::FabricContainerActivatorServiceExeName = L"FabricCAS.exe";
#endif

std::wstring const Constants::WorkingDirectory = L"WorkingDirectory";

std::wstring const Constants::HostedServiceSectionName = L"HostedService/";
std::wstring const Constants::HostedServiceParamExeName = L"ExePath";
std::wstring const Constants::HostedServiceParamArgs = L"Arguments";
std::wstring const Constants::HostedServiceParamDisabled = L"Disabled";
std::wstring const Constants::HostedServiceParamCtrlCSenderPath = L"CtrlCSenderPath";
std::wstring const Constants::HostedServiceParamServiceNodeName = L"ServiceNodeName";
std::wstring const Constants::HostedServiceEnvironmentParam = L"Environment";
std::wstring const Constants::HostedServicePortParam = L"Port";
std::wstring const Constants::HostedServiceProtocolParam = L"Protocol";

std::wstring const Constants::RunasAccountName = L"RunAsAccountName";
std::wstring const Constants::RunasAccountType = L"RunAsAccountType";
std::wstring const Constants::RunasPassword = L"RunAsPassword";
std::wstring const Constants::HostedServiceSSLCertStoreName = L"ServerAuthX509StoreName";
std::wstring const Constants::HostedServiceSSLCertFindType = L"ServerAuthX509FindType";
std::wstring const Constants::HostedServiceSSLCertFindValue = L"ServerAuthX509FindValue";

std::wstring const Constants::HostedServiceRgPolicies = L"NodeSfssRgPolicies";
std::wstring const Constants::HostedServiceCpusetCpus = L"ProcessCpusetCpus";
std::wstring const Constants::HostedServiceCpuShares = L"ProcessCpuShares";
std::wstring const Constants::HostedServiceMemoryInMB = L"ProcessMemoryInMB";
std::wstring const Constants::HostedServiceMemorySwapInMB = L"ProcessMemorySwapInMB";

std::wstring const Constants::FabricActivatorAddressEnvVariable = L"FabricActivatorAddress";

int const Constants::RestartManager::NodePollingIntervalForRepairTaskInSeconds = 10;

// 600 seconds
// There is no foolproof way to predict a good timeout value here
// as it depends on the density of apps being hosted and how long they
// take to release all the allocations in ktl after all pending IO's
// that are completed
std::uint32_t const Constants::Ktl::AbortTimeoutMilliseconds = 600000;

std::wstring const Constants::Log = L"Log";

std::wstring const Constants::NativeSystemServiceHostId = L"9E7B4F14-6685-4BF5-BC5B-DDCD5305EAD3";

WStringLiteral const Constants::ContainerApiResult = L"ContainerApiResult";

#if defined(PLATFORM_UNIX)
std::wstring const Constants::AppRunAsAccount      = L"sfappsuser";
std::wstring const Constants::AppRunAsAccountGroup = L"sfuser";
std::wstring const Constants::CgroupPrefix = L"fabric";
// When using cgroups, we will use this value to set code package period
const std::int32_t Constants::CgroupsCpuPeriod = 100000;

std::string const Constants::DockerInfo = "/v1.24/info";
std::string const Constants::Containers = "/containers";
std::string const Constants::VolumesCreate = "/volumes/create";
std::string const Constants::ContainersCreate = "/containers/create";
std::string const Constants::ContainersStart = "/start";
StringLiteral Constants::ContainersStop = "/containers/{0}/stop?t={1}";
StringLiteral Constants::ContainersForceRemove = "/containers/{0}?force=1";

std::string const Constants::NetworkSetup::OverlayNetworkBaseUrl = "http://localhost:10090";
std::string const Constants::NetworkSetup::OverlayNetworkUpdateRoutes = "/sf/network/publishNetworkMapping";
std::string const Constants::NetworkSetup::OverlayNetworkAttachContainer = "/sf/network/createAndattachEndpoint";
std::string const Constants::NetworkSetup::OverlayNetworkDetachContainer = "/sf/endpoints/detach";

std::wstring const Constants::CrioCgroupName = L"/crio-conmon-";
#else
// When using job objects, 10000 represents all available cores.
const std::int32_t Constants::JobObjectCpuCyclesNumber = 10000;

std::wstring const Constants::DockerInfo = L"{0}/v1.24/info";
std::wstring const Constants::EventsSince = L"{0}/events?since={1}&filters={2}";
std::wstring const Constants::EventsSinceUntil = L"{0}/events?since={1}&until={2}&filters={3}";
std::wstring const Constants::EventsFilter = L"{\"type\":[\"container\"],\"event\":[\"die\",\"stop\"]}";
std::wstring const Constants::EventsFilterWithHealth = L"{\"type\":[\"container\"],\"event\":[\"die\",\"stop\",\"health_status\"]}";
std::wstring const Constants::ContainersCreate = L"{0}/containers/create?name={1}";
std::wstring const Constants::ContainersInspect = L"{0}/containers/{1}/json";
std::wstring const Constants::ContainersExec = L"{0}/containers/{1}/exec";
std::wstring const Constants::ContainersStart = L"{0}/containers/{1}/start";
std::wstring const Constants::ContainersStop = L"{0}/containers/{1}/stop?t={2}";
std::wstring const Constants::ContainersForceRemove = L"{0}/containers/{1}?force=1";
std::wstring const Constants::VolumesCreate = L"{0}/volumes/create";
std::wstring const Constants::NetworkNatConnect = L"{0}/networks/nat/connect";
std::wstring const Constants::ExecStart = L"{0}/exec/{1}/start";

std::wstring const Constants::NetworkSetup::OverlayNetworkUpdateRoutes = L"http://localhost:10090/sf/network/publishNetworkMapping";
std::wstring const Constants::NetworkSetup::OverlayNetworkAttachContainer = L"http://localhost:10090/sf/network/createAndattachEndpoint";
std::wstring const Constants::NetworkSetup::OverlayNetworkDetachContainer = L"http://localhost:10090/sf/endpoints/detach";
#endif

std::wstring const Constants::ContainersLogsUriPath = L"containers/{0}/logs?stderr=1&stdout=1&timestamps=0&tail={1}";
std::string const Constants::ContentTypeJson = "application/json";
std::wstring const Constants::DefaultContainerLogsTail = L"100";
std::wstring const Constants::ContainerLogDriverOptionLogBasePathKey = L"logRoot";
std::wstring const Constants::ContainerLogRemovalMarkerFile = L"RemoveContainerLog.txt";
std::wstring const Constants::ContainerLogProcessMarkerFile = L"ProcessContainerLog.txt";

GlobalWString Constants::HttpGetVerb = make_global<std::wstring>(L"GET");
GlobalWString Constants::HttpPostVerb = make_global<std::wstring>(L"POST");
GlobalWString Constants::HttpPutVerb = make_global<std::wstring>(L"PUT");
GlobalWString Constants::HttpDeleteVerb = make_global<std::wstring>(L"DELETE");
GlobalWString Constants::HttpHeadVerb = make_global<std::wstring>(L"HEAD");
GlobalWString Constants::HttpOptionsVerb = make_global<std::wstring>(L"OPTIONS");
GlobalWString Constants::HttpTraceVerb = make_global<std::wstring>(L"TRACE");
GlobalWString Constants::HttpConnectVerb = make_global<std::wstring>(L"CONNECT");
GlobalWString Constants::HttpContentTypeJson = make_global<std::wstring>(L"application/json");

// This has to be in sync with the ServiceFabricServiceModel.xsd EnvironmentVariableType attribute Type
// and FabricCAS ContainerImageDownloader Type enum.
GlobalWString Constants::SecretsStoreRef = make_global<std::wstring>(L"SecretsStoreRef");
GlobalWString Constants::Encrypted = make_global<std::wstring>(L"Encrypted");

GlobalWString Constants::FileStoreServiceUserGroup = make_global<std::wstring>(L"FSSGroupffffffff");
