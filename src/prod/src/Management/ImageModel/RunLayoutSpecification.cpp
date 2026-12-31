// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"
#include "Common/Path.h"
#include "Common/Utility.h"

import std;
import opensf.imagemodel;
import opensf.imagemodel.names;

using namespace Common;
using namespace Management;
using namespace ImageModel;

GlobalWString RunLayoutSpecification::SharedFolderSuffix = make_global<std::wstring>(L".lk");
RunLayoutSpecification::RunLayoutSpecification()
    : runRoot_()
{
}

RunLayoutSpecification::RunLayoutSpecification(std::wstring const & runRoot)
    : runRoot_(runRoot)
{
}

std::wstring RunLayoutSpecification::GetApplicationFolder(
    std::wstring const & applicationId) const
{
    return Path::Combine(runRoot_, applicationId);
}

std::wstring RunLayoutSpecification::GetApplicationWorkFolder(
    std::wstring const & applicationId) const
{
    return Path::Combine(GetApplicationFolder(applicationId), L"work");
}

std::wstring RunLayoutSpecification::GetApplicationLogFolder(
    std::wstring const & applicationId) const
{
    return Path::Combine(GetApplicationFolder(applicationId), L"log");
}

std::wstring RunLayoutSpecification::GetApplicationTempFolder(
    std::wstring const & applicationId) const
{
    return Path::Combine(GetApplicationFolder(applicationId), L"temp");
}

std::wstring RunLayoutSpecification::GetApplicationSettingsFolder(
    std::wstring const & applicationId) const
{
    return Path::Combine(GetApplicationFolder(applicationId), L"settings");
}

std::wstring RunLayoutSpecification::GetApplicationPackageFile(
    std::wstring const & applicationId,
    std::wstring const & applicationRolloutVersion) const
{
    return Path::Combine(
        GetApplicationFolder(applicationId),
        FileNamePattern::GetApplicationPackageFileName(applicationRolloutVersion));
}

std::wstring RunLayoutSpecification::GetServicePackageFile(
    std::wstring const & applicationId,
    std::wstring const & servicePackageName,
    std::wstring const & servicePackageRolloutVersion) const
{
    return Path::Combine(
        GetApplicationFolder(applicationId),
        FileNamePattern::GetServicePackageFileName(servicePackageName, servicePackageRolloutVersion));
}

std::wstring RunLayoutSpecification::GetCurrentServicePackageFile(
    std::wstring const & applicationId,
    std::wstring const & servicePackageName,
    std::wstring const & servicePackageActivationId) const
{
    std::wstring servicePackageFileName(servicePackageName);

    if (!servicePackageActivationId.empty())
    {
        servicePackageFileName.append(L".");
        servicePackageFileName.append(servicePackageActivationId);
    }

    return GetServicePackageFile(
        applicationId,
        servicePackageFileName,
        L"Current");
}

std::wstring RunLayoutSpecification::GetEndpointDescriptionsFile(
    std::wstring const & applicationId,
    std::wstring const & servicePackageName,
    std::wstring const & servicePackageActivationId) const
{
    std::wstring endpointDescriptionsFile(servicePackageName);

    if (!servicePackageActivationId.empty())
    {
        endpointDescriptionsFile.append(L".");
        endpointDescriptionsFile.append(servicePackageActivationId);
    }

    endpointDescriptionsFile.append(L".Endpoints.txt");

    return Path::Combine(
        GetApplicationFolder(applicationId),
        endpointDescriptionsFile);
}


std::wstring RunLayoutSpecification::GetPrincipalSIDsFile(
    std::wstring const & applicationId) const
{
    std::wstring sidsFile = L"Application.Sids.txt";

    return Path::Combine(
        GetApplicationFolder(applicationId),
        sidsFile);
}

std::wstring RunLayoutSpecification::GetServiceManifestFile(
    std::wstring const & applicationId,
    std::wstring const & serviceManifestName,
    std::wstring const & serviceManifestVersion) const
{
    return Path::Combine(
        GetApplicationFolder(applicationId),
        FileNamePattern::GetServiceManifestFileName(serviceManifestName, serviceManifestVersion));
}

std::wstring RunLayoutSpecification::GetCodePackageFolder(
    std::wstring const & applicationId,
    std::wstring const & servicePackageName,
    std::wstring const & codePackageName,
    std::wstring const & codePackageVersion,
    bool isShared) const
{
    std::wstring path = Path::Combine(
        GetApplicationFolder(applicationId),
        FolderNamePattern::GetCodePackageFolderName(
            servicePackageName,
            codePackageName,
            codePackageVersion));

    if (isShared)
    {
        path.append(RunLayoutSpecification::SharedFolderSuffix);
    }
    return path;
}

std::wstring RunLayoutSpecification::GetConfigPackageFolder(
    std::wstring const & applicationId,
    std::wstring const & servicePackageName,
    std::wstring const & configPackageName,
    std::wstring const & configPackageVersion,
    bool isShared) const
{
    std::wstring path = Path::Combine(
        GetApplicationFolder(applicationId),
        FolderNamePattern::GetConfigPackageFolderName(
            servicePackageName,
            configPackageName,
            configPackageVersion));

    if (isShared)
    {
        return path.append(RunLayoutSpecification::SharedFolderSuffix);
    }
    return path;
}

std::wstring RunLayoutSpecification::GetDataPackageFolder(
    std::wstring const & applicationId,
    std::wstring const & servicePackageName,
    std::wstring const & dataPackageName,
    std::wstring const & dataPackageVersion,
    bool isShared) const
{
    std::wstring path = Path::Combine(
        GetApplicationFolder(applicationId),
        FolderNamePattern::GetDataPackageFolderName(
            servicePackageName,
            dataPackageName,
            dataPackageVersion));

    if (isShared)
    {
        path.append(RunLayoutSpecification::SharedFolderSuffix);
    }
    return path;
}

std::wstring RunLayoutSpecification::GetSettingsFile(
    std::wstring const & configPackageFolder) const
{
    return Path::Combine(configPackageFolder, *(FileNamePattern::SettingsFileName));
}

std::wstring RunLayoutSpecification::GetSubPackageArchiveFile(
    std::wstring const & packageFolder) const
{
    return ImageModelUtility::GetSubPackageArchiveFileName(packageFolder);
}
