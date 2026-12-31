// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Common/Utility.h"

module opensf.imagemodel.names;

import std;
import opensf.common.formatting;
import opensf.common.strings;

using namespace Common;
using namespace Management;
using namespace ImageModel;

GlobalWString FileNamePattern::ArchiveExtension = make_global<std::wstring>(L"zip");
GlobalWString FileNamePattern::SettingsFileName = make_global<std::wstring>(L"Settings.xml");

std::wstring FileNamePattern::GetApplicationPackageFileName(
    std::wstring const & applicationRolloutVersion)
{
    std::wstring applicationInstanceFileName(L"App.");
    applicationInstanceFileName.append(applicationRolloutVersion);
    applicationInstanceFileName.append(L".xml");

    return applicationInstanceFileName;
}

std::wstring FileNamePattern::GetServicePackageFileName(
    std::wstring const & servicePackageName,
    std::wstring const & servicePackageRolloutVersion)
{
    std::wstring packageFileName(servicePackageName);
    packageFileName.append(L".Package.");
    packageFileName.append(servicePackageRolloutVersion);
    packageFileName.append(L".xml");

    return packageFileName;
}

std::wstring FileNamePattern::GetServicePackageContextFileName(
    std::wstring const & servicePackageName,
    std::wstring const & servicePackageRolloutVersion)
{
    std::wstring packageContextFileName(servicePackageName);
    packageContextFileName.append(L".Context.");
    packageContextFileName.append(servicePackageRolloutVersion);
    packageContextFileName.append(L".txt");

    return packageContextFileName;
}

std::wstring FileNamePattern::GetServiceManifestFileName(
    std::wstring const & serviceManifestName,
    std::wstring const & serviceManifestVersion)
{
    std::wstring serviceManifestFileName(serviceManifestName);
    serviceManifestFileName.append(L".Manifest.");
    serviceManifestFileName.append(serviceManifestVersion);
    serviceManifestFileName.append(L".xml");

    return serviceManifestFileName;
}

std::wstring FileNamePattern::GetChecksumFileName(
    std::wstring const & name)
{
    std::wstring checksumFileName(name);
    checksumFileName.append(L".checksum");

    return checksumFileName;
}

bool FileNamePattern::IsArchiveFile(
    std::wstring const & fileName)
{
    return StringUtility::EndsWith(fileName, wformatString(".{0}", *ArchiveExtension));
}

std::wstring FileNamePattern::GetSubPackageArchiveFileName(
    std::wstring const & packageFolderName)
{
    return wformatString("{0}.{1}", packageFolderName, *ArchiveExtension);
}

std::wstring FileNamePattern::GetSubPackageExtractedFolderName(
    std::wstring const & archiveFileName)
{
    auto ext = wformatString(".{0}", *ArchiveExtension);
    auto startPos = archiveFileName.rfind(ext);
    if (startPos == std::string::npos)
    {
        return archiveFileName;
    }

    auto result = archiveFileName;
    StringUtility::Replace<std::wstring>(result, ext, L"", startPos);
    return result;
}

std::wstring FolderNamePattern::GetCodePackageFolderName(
   std::wstring const & serviceManifestOrPackageName,
   std::wstring const & codePackageName,
   std::wstring const & codePackageVersion)
{
    return GetSubPackageFolderName(
        serviceManifestOrPackageName,
        codePackageName,
        codePackageVersion);
}

std::wstring FolderNamePattern::GetDataPackageFolderName(
    std::wstring const & serviceManifestOrPackageName,
    std::wstring const & dataPackageName,
    std::wstring const & dataPackageVersion)
{
    return GetSubPackageFolderName(
        serviceManifestOrPackageName,
        dataPackageName,
        dataPackageVersion);
}

std::wstring FolderNamePattern::GetConfigPackageFolderName(
    std::wstring const & serviceManifestOrPackageName,
    std::wstring const & configPackageName,
    std::wstring const & configPackageVersion)
{
    return GetSubPackageFolderName(
        serviceManifestOrPackageName,
        configPackageName,
        configPackageVersion);
}

std::wstring FolderNamePattern::GetSubPackageFolderName(
    std::wstring const & serviceManifestOrPackageName,
    std::wstring const & subPackageName,
    std::wstring const & subPackageVersion)
{
    std::wstring subPackageFolderName(serviceManifestOrPackageName);
    subPackageFolderName.append(L".");
    subPackageFolderName.append(subPackageName);
    subPackageFolderName.append(L".");
    subPackageFolderName.append(subPackageVersion);

    return subPackageFolderName;
}
