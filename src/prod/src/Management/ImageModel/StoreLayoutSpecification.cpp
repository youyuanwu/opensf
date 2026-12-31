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

GlobalWString StoreLayoutSpecification::Store = make_global<std::wstring>(L"Store");

StoreLayoutSpecification::StoreLayoutSpecification()
	: storeRoot_(Store)
{
}

StoreLayoutSpecification::StoreLayoutSpecification(std::wstring const & storeRoot)
	: storeRoot_(Path::Combine(storeRoot, *Store))
{
}

std::wstring StoreLayoutSpecification::GetApplicationManifestFile(
    std::wstring const & applicationTypeName,
    std::wstring const & applicationTypeVersion) const
{
    std::wstring applicationManifestFileName(L"ApplicationManifest.");
    applicationManifestFileName.append(applicationTypeVersion);
    applicationManifestFileName.append(L".xml");

    return Path::Combine(
        GetApplicationTypeFolder(applicationTypeName), 
        applicationManifestFileName);
}

std::wstring StoreLayoutSpecification::GetApplicationInstanceFile(
    std::wstring const & applicationTypeName,
    std::wstring const & applicationId,
    std::wstring const & applicationInstanceVersion) const
{
    std::wstring applicationInstanceFileName(L"ApplicationInstance.");
    applicationInstanceFileName.append(applicationInstanceVersion);
    applicationInstanceFileName.append(L".xml");

    return Path::Combine(
        GetApplicationInstanceFolder(applicationTypeName, applicationId),
        applicationInstanceFileName);
}

std::wstring StoreLayoutSpecification::GetApplicationPackageFile(
    std::wstring const & applicationTypeName,
    std::wstring const & applicationId,
    std::wstring const & applicationRolloutVersion) const
{
    std::wstring applicationInstanceFileName(L"ApplicationPackage.");
    applicationInstanceFileName.append(applicationRolloutVersion);
    applicationInstanceFileName.append(L".xml");

    return Path::Combine(
        GetApplicationInstanceFolder(applicationTypeName, applicationId),
        applicationInstanceFileName);
}

std::wstring StoreLayoutSpecification::GetServicePackageFile(
    std::wstring const & applicationTypeName,
    std::wstring const & applicationId,
    std::wstring const & servicePackageName,
    std::wstring const & servicePackageRolloutVersion) const
{
    return Path::Combine(
        GetApplicationInstanceFolder(applicationTypeName, applicationId),
        FileNamePattern::GetServicePackageFileName(servicePackageName, servicePackageRolloutVersion));
}

std::wstring StoreLayoutSpecification::GetServiceManifestFile(
    std::wstring const & applicationTypeName,
    std::wstring const & serviceManifestName,
    std::wstring const & serviceManifestVersion) const
{
    return Path::Combine(
        GetApplicationTypeFolder(applicationTypeName),
        FileNamePattern::GetServiceManifestFileName(serviceManifestName, serviceManifestVersion));
}

std::wstring StoreLayoutSpecification::GetServiceManifestChecksumFile(
    std::wstring const & applicationTypeName,
    std::wstring const & serviceManifestName,
    std::wstring const & serviceManifestVersion) const
{
    return FileNamePattern::GetChecksumFileName(GetServiceManifestFile(
        applicationTypeName,
        serviceManifestName,
        serviceManifestVersion));
}

std::wstring StoreLayoutSpecification::GetCodePackageFolder(
    std::wstring const & applicationTypeName,
    std::wstring const & serviceManifestName,
    std::wstring const & codePackageName,
    std::wstring const & codePackageVersion) const
{
    return Path::Combine(
        GetApplicationTypeFolder(applicationTypeName),
        FolderNamePattern::GetCodePackageFolderName(
            serviceManifestName,
            codePackageName,
            codePackageVersion));
}

std::wstring StoreLayoutSpecification::GetCodePackageChecksumFile(
    std::wstring const & applicationTypeName,
    std::wstring const & serviceManifestName,
    std::wstring const & codePackageName,
    std::wstring const & codePackageVersion) const
{
    return FileNamePattern::GetChecksumFileName(GetCodePackageFolder(
        applicationTypeName,
        serviceManifestName,
        codePackageName,
        codePackageVersion));
}

std::wstring StoreLayoutSpecification::GetConfigPackageFolder(
    std::wstring const & applicationTypeName,
    std::wstring const & serviceManifestName,
    std::wstring const & configPackageName,
    std::wstring const & configPackageVersion) const
{
    return Path::Combine(
        GetApplicationTypeFolder(applicationTypeName),
        FolderNamePattern::GetConfigPackageFolderName(
            serviceManifestName,
            configPackageName,
            configPackageVersion));
}

std::wstring StoreLayoutSpecification::GetConfigPackageChecksumFile(
    std::wstring const & applicationTypeName,
    std::wstring const & serviceManifestName,
    std::wstring const & configPackageName,
    std::wstring const & configPackageVersion) const
{
    return FileNamePattern::GetChecksumFileName(GetConfigPackageFolder(
        applicationTypeName,
        serviceManifestName,
        configPackageName,
        configPackageVersion));
}

std::wstring StoreLayoutSpecification::GetDataPackageFolder(
    std::wstring const & applicationTypeName,
    std::wstring const & serviceManifestName,
    std::wstring const & dataPackageName,
    std::wstring const & dataPackageVersion) const
{
    return Path::Combine(
        GetApplicationTypeFolder(applicationTypeName),
        FolderNamePattern::GetDataPackageFolderName(
            serviceManifestName,
            dataPackageName,
            dataPackageVersion));
}

std::wstring StoreLayoutSpecification::GetDataPackageChecksumFile(
    std::wstring const & applicationTypeName,
    std::wstring const & serviceManifestName,
    std::wstring const & dataPackageName,
    std::wstring const & dataPackageVersion) const
{
    return FileNamePattern::GetChecksumFileName(GetDataPackageFolder(
        applicationTypeName,
        serviceManifestName,
        dataPackageName,
        dataPackageVersion));
}

std::wstring StoreLayoutSpecification::GetSettingsFile(
    std::wstring const & configPackageFolder) const
{
    return Path::Combine(configPackageFolder, *(FileNamePattern::SettingsFileName));
}

std::wstring StoreLayoutSpecification::GetApplicationTypeFolder(
    std::wstring const & applicationTypeName) const
{
    return Path::Combine(storeRoot_, applicationTypeName);
}

std::wstring StoreLayoutSpecification::GetApplicationInstanceFolder(
    std::wstring const & applicationTypeName,
    std::wstring const & applicationId) const
{
    std::wstring applicationFolder = Path::Combine(GetApplicationTypeFolder(applicationTypeName), L"apps");
    return Path::Combine(applicationFolder, applicationId);
}

std::wstring StoreLayoutSpecification::GetSubPackageArchiveFile(
    std::wstring const & packageFolder) const
{
    return ImageModelUtility::GetSubPackageArchiveFileName(packageFolder);
}

std::wstring StoreLayoutSpecification::GetSubPackageExtractedFolder(
    std::wstring const & archiveFile) const
{
    return ImageModelUtility::GetSubPackageExtractedFolderName(archiveFile);
}
