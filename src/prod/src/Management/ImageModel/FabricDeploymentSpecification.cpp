// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/DateTime.h"
#include "Common/Path.h"

import std;
import opensf.common.formatting;
import opensf.imagemodel;

using namespace Common;
using namespace Management;
using namespace ImageModel;

FabricDeploymentSpecification::FabricDeploymentSpecification()
    : dataRoot_()
{
}

FabricDeploymentSpecification::FabricDeploymentSpecification(std::wstring const & dataRoot)
    : dataRoot_(dataRoot)
{
    logRoot_ = Path::Combine(dataRoot_, L"Log");
}

FabricDeploymentSpecification::FabricDeploymentSpecification(std::wstring const & dataRoot, std::wstring const & logRoot)
    : dataRoot_(dataRoot),
    logRoot_(logRoot)
{    
}

FabricDeploymentSpecification::FabricDeploymentSpecification(FabricDeploymentSpecification const &) = default;

FabricDeploymentSpecification & FabricDeploymentSpecification::operator=(FabricDeploymentSpecification const &) = default;

void FabricDeploymentSpecification::set_DataRoot(std::wstring const & value)
{ 
    dataRoot_.assign(value); 
    if (logRoot_ == L"")
    {
        logRoot_ = Path::Combine(dataRoot_, L"log");
    }
}

std::wstring FabricDeploymentSpecification::GetLogFolder() const
{
    return logRoot_;
}

std::wstring FabricDeploymentSpecification::GetTracesFolder() const
{
    std::wstring logFolder = GetLogFolder();
    return Path::Combine(logFolder, L"Traces");
}

std::wstring FabricDeploymentSpecification::GetCrashDumpsFolder() const
{
    std::wstring logFolder = GetLogFolder();
    return Path::Combine(logFolder, L"CrashDumps");
}

std::wstring FabricDeploymentSpecification::GetApplicationCrashDumpsFolder() const
{
    std::wstring logFolder = GetLogFolder();
    return Path::Combine(logFolder, L"ApplicationCrashDumps");
}

std::wstring FabricDeploymentSpecification::GetAppInstanceDataFolder() const
{
    std::wstring logFolder = GetLogFolder();
    return Path::Combine(logFolder, L"AppInstanceData");
}

std::wstring FabricDeploymentSpecification::GetAppInstanceEtlDataFolder() const
{
    std::wstring appInstanceDataFolder = GetAppInstanceDataFolder();
    return Path::Combine(appInstanceDataFolder, L"Etl");
}

std::wstring FabricDeploymentSpecification::GetPerformanceCountersBinaryFolder() const
{
    std::wstring logFolder = GetLogFolder();
    return Path::Combine(logFolder, L"PerformanceCountersBinary");
}

std::wstring FabricDeploymentSpecification::GetTargetInformationFile() const
{    
    return Path::Combine(dataRoot_, L"TargetInformation.xml");
}

std::wstring FabricDeploymentSpecification::GetNodeFolder(std::wstring const & nodeName) const
{
    return Path::Combine(dataRoot_, nodeName);
}

std::wstring FabricDeploymentSpecification::GetFabricFolder(std::wstring const & nodeName) const
{
    std::wstring nodeFolder = GetNodeFolder(nodeName);
    return Path::Combine(nodeFolder, L"Fabric");
}


std::wstring FabricDeploymentSpecification::GetCurrentClusterManifestFile(std::wstring const & nodeName) const
{
    std::wstring fabricFolder = GetFabricFolder(nodeName);
    return Path::Combine(fabricFolder, L"ClusterManifest.current.xml");
}

std::wstring FabricDeploymentSpecification::GetVersionedClusterManifestFile(std::wstring const & nodeName, std::wstring const & version) const
{
    std::wstring fabricFolder = GetFabricFolder(nodeName);
    std::wstring fileName = wformatString("ClusterManifest.{0}.xml", version);
    return Path::Combine(fabricFolder, fileName);
}

std::wstring FabricDeploymentSpecification::GetInstallerScriptFile(std::wstring const & nodeName) const
{
#if defined(PLATFORM_UNIX)
    std::wstring fileName = wformatString("startservicefabricupdater.{0}.sh", nodeName);
#else
    std::wstring fileName = wformatString("MSIInstaller.{0}.bat", nodeName);
#endif
    return Path::Combine(dataRoot_, fileName);
}

std::wstring FabricDeploymentSpecification::GetInstallerLogFile(std::wstring const & nodeName, std::wstring const & codeVersion) const
{
    std::wstring logFolder = GetTracesFolder();
#if defined(PLATFORM_UNIX)
    std::wstring logFileName = wformatString("startservicefabricupdater_{0}_{1}_{2}.log", nodeName, codeVersion, DateTime::Now().Ticks);
#else
    std::wstring logFileName = wformatString("MsiInstaller_{0}_{1}_{2}.log", nodeName, codeVersion, DateTime::Now().Ticks);
#endif
    return Path::Combine(logFolder, logFileName);
}

#if defined(PLATFORM_UNIX)
std::wstring FabricDeploymentSpecification::GetUpgradeScriptFile(std::wstring const & nodeName) const
{
    std::wstring fileName = wformatString("doupgrade.{0}.sh", nodeName);
    return Path::Combine(dataRoot_, fileName);
}
#endif

std::wstring FabricDeploymentSpecification::GetInfrastructureManfiestFile(std::wstring const & nodeName)
{
    std::wstring dataFolder = GetDataDeploymentFolder(nodeName);
    return Path::Combine(dataFolder, L"InfrastructureManifest.xml");
}

std::wstring FabricDeploymentSpecification::GetConfigurationDeploymentFolder(std::wstring const & nodeName, std::wstring const & configVersion) const
{
    std::wstring fabricFolder = GetFabricFolder(nodeName);
    std::wstring configFolderName = wformatString("Fabric.Config.{0}", configVersion);
    return Path::Combine(fabricFolder, configFolderName);
}

std::wstring FabricDeploymentSpecification::GetDataDeploymentFolder(std::wstring const & nodeName) const
{
    std::wstring fabricFolder = GetFabricFolder(nodeName);
    return Path::Combine(fabricFolder, L"Fabric.Data");
}

std::wstring FabricDeploymentSpecification::GetCodeDeploymentFolder(std::wstring const & nodeName, std::wstring const & service) const
{
    std::wstring fabricFolder = GetFabricFolder(nodeName);
    std::wstring codeFolderName = wformatString("{0}.Code", service);
    return Path::Combine(fabricFolder, codeFolderName);
}

std::wstring FabricDeploymentSpecification::GetWorkFolder(std::wstring const & nodeName) const
{
    std::wstring fabricFolder = GetFabricFolder(nodeName);
    return Path::Combine(fabricFolder, L"work");
}

std::wstring FabricDeploymentSpecification::GetInstalledBinaryFolder(std::wstring const & installationDirectory, std::wstring const & service) const
{
    std::wstring codeFolderName = wformatString("{0}.Code", service);
    return Path::Combine(Path::Combine(installationDirectory, L"Fabric"), codeFolderName);
}

std::wstring FabricDeploymentSpecification::GetCurrentFabricPackageFile(std::wstring const & nodeName) const
{
    std::wstring fabricFolder = GetFabricFolder(nodeName);
    return Path::Combine(fabricFolder, L"Fabric.Package.current.xml");
}

std::wstring FabricDeploymentSpecification::GetVersionedFabricPackageFile(std::wstring const & nodeName, std::wstring const & version) const
{
    std::wstring fabricFolder = GetFabricFolder(nodeName);
    std::wstring fileName = wformatString("Fabric.Package.{0}.xml", version);
    return Path::Combine(fabricFolder, fileName);
}

std::wstring FabricDeploymentSpecification::GetQueryTraceFolder() const
{
    std::wstring logFolder = GetLogFolder();
    return Path::Combine(logFolder, L"QueryTraces");
}
