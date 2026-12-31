// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Path.h"

import std;
import opensf.imagemodel;
import opensf.imagemodel.names;

using namespace Common;
using namespace Management;
using namespace ImageModel;

BuildLayoutSpecification::BuildLayoutSpecification()
    : buildRoot_()
{
}

BuildLayoutSpecification::BuildLayoutSpecification(std::wstring const & buildRoot)
    : buildRoot_(buildRoot)
{
}

std::wstring BuildLayoutSpecification::GetApplicationManifestFile() const
{
    return Path::Combine(buildRoot_, L"ApplicationManifest.xml");
}

// Same scheme for code/config/data packages
std::wstring BuildLayoutSpecification::GetSubPackageArchiveFile(
    std::wstring const & packageFolder) const
{
    return ImageModelUtility::GetSubPackageArchiveFileName(packageFolder);
}

std::wstring BuildLayoutSpecification::GetSubPackageExtractedFolder(std::wstring const & archiveFile) const
{
    return ImageModelUtility::GetSubPackageExtractedFolderName(archiveFile);
}

bool BuildLayoutSpecification::IsArchiveFile(std::wstring const & fileName) const
{
    return FileNamePattern::IsArchiveFile(fileName);
}

std::wstring BuildLayoutSpecification::GetServiceManifestFile(
    std::wstring const & serviceManifestName) const
{
    return Path::Combine(
        GetServiceManifestFolder(serviceManifestName), 
        L"ServiceManifest.xml");
}

std::wstring BuildLayoutSpecification::GetServiceManifestChecksumFile(
    std::wstring const & serviceManifestName) const
{
    return FileNamePattern::GetChecksumFileName(GetServiceManifestFile(serviceManifestName));
}

std::wstring BuildLayoutSpecification::GetCodePackageFolder(
    std::wstring const & serviceManifestName,
    std::wstring const & codePackageName) const
{
    return Path::Combine(
        GetServiceManifestFolder(serviceManifestName), 
        codePackageName);
}

std::wstring BuildLayoutSpecification::GetCodePackageChecksumFile(
    std::wstring const & serviceManifestName,
    std::wstring const & codePackageName) const
{
    std::wstring codePackageFolder = GetCodePackageFolder(
        serviceManifestName, 
        codePackageName);

    return FileNamePattern::GetChecksumFileName(codePackageFolder);
}

std::wstring BuildLayoutSpecification::GetConfigPackageFolder(
    std::wstring const & serviceManifestName,
    std::wstring const & configPackageName) const
{
    return Path::Combine(
        GetServiceManifestFolder(serviceManifestName), 
        configPackageName);
}

std::wstring BuildLayoutSpecification::GetConfigPackageChecksumFile(
    std::wstring const & serviceManifestName,
    std::wstring const & configPackageName) const
{
    std::wstring configPackageFolder = GetConfigPackageFolder(
        serviceManifestName, 
        configPackageName);

    return FileNamePattern::GetChecksumFileName(configPackageFolder);
}

std::wstring BuildLayoutSpecification::GetDataPackageFolder(
    std::wstring const & serviceManifestName,
    std::wstring const & dataPackageName) const
{
   return Path::Combine(
        GetServiceManifestFolder(serviceManifestName), 
        dataPackageName);
}

std::wstring BuildLayoutSpecification::GetDataPackageChecksumFile(
    std::wstring const & serviceManifestName,
    std::wstring const & dataPackageName) const
{
    std::wstring dataPackageFolder = GetConfigPackageFolder(
        serviceManifestName,
        dataPackageName);

   return FileNamePattern::GetChecksumFileName(dataPackageFolder);
}

std::wstring BuildLayoutSpecification::GetSettingsFile(
    std::wstring const & configPackageFolder) const
{
    return Path::Combine(configPackageFolder, *(FileNamePattern::SettingsFileName));
}

std::wstring BuildLayoutSpecification::GetChecksumFile(std::wstring const & fileOrDirectoryName) const
{
    return FileNamePattern::GetChecksumFileName(fileOrDirectoryName);
}

std::wstring BuildLayoutSpecification::GetServiceManifestFolder(
    std::wstring const & serviceManifestName) const
{
    return Path::Combine(buildRoot_, serviceManifestName);
}
