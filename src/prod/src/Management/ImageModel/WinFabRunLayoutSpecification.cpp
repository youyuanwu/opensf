// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/FabricCodeVersion.h"
#include "Common/FabricEnvironment.h"
#include "Common/Path.h"

import std;
import opensf.common.formatting;
import opensf.imagemodel;

using namespace Common;
using namespace Management;
using namespace ImageModel;

WinFabRunLayoutSpecification::WinFabRunLayoutSpecification()
	: windowsFabRoot_()
{
}

WinFabRunLayoutSpecification::WinFabRunLayoutSpecification(std::wstring const & root)
	: windowsFabRoot_(root)
{
}

std::wstring WinFabRunLayoutSpecification::GetPatchFile(std::wstring const & version) const
{    
    return Path::Combine(
        windowsFabRoot_, 
        GetPatchFileName(version, false));
}

std::wstring WinFabRunLayoutSpecification::GetCabPatchFile(std::wstring const & version) const
{
    return Path::Combine(
        windowsFabRoot_,
        GetPatchFileName(version, true));
}

std::wstring WinFabRunLayoutSpecification::GetPatchFileName(std::wstring const & version, bool useCabFile) const
{
    FabricCodeVersion codeVersion;
    auto error = FabricCodeVersion::FromString(version, codeVersion);
    ASSERT_IF(!error.IsSuccess(), "{0} is not FabricCodeVersion", version);

#if defined(PLATFORM_UNIX)
    std::wstring fileName(L"servicefabric_");
#else
    std::wstring fileName(L"WindowsFabric.");
#endif
    fileName.append(version);
    if (useCabFile)
    {
        fileName.append(L".cab");
    }
    else
    {
#if defined(PLATFORM_UNIX)
        Common::LinuxPackageManagerType::Enum packageManagerType;
        auto error = FabricEnvironment::GetLinuxPackageManagerType(packageManagerType);
        ASSERT_IF(!error.IsSuccess(), "GetLinuxPackageManagerType failed. Type: {0}. Error: {1}", packageManagerType, error);
        CODING_ERROR_ASSERT(packageManagerType != Common::LinuxPackageManagerType::Enum::Unknown);
        switch (packageManagerType)
        {
        case Common::LinuxPackageManagerType::Enum::Deb:
            fileName.append(L".deb");
            break;
        case Common::LinuxPackageManagerType::Enum::Rpm:
            fileName.append(L".rpm");
            break;
        }
#else
        fileName.append(L".msi");
#endif
    }

    return fileName;
}

std::wstring WinFabRunLayoutSpecification::GetCodePackageFolder(std::wstring const & version) const
{
    FabricCodeVersion codeVersion;
    auto error = FabricCodeVersion::FromString(version, codeVersion);
    ASSERT_IF(!error.IsSuccess(), "{0} is not FabricCodeVersion", version);

    std::wstring wfCodePackageDirName(L"WindowsFabric.");
    wfCodePackageDirName.append(version);

    return Path::Combine(
        windowsFabRoot_,
        wfCodePackageDirName);
}

std::wstring WinFabRunLayoutSpecification::GetClusterManifestFile(std::wstring const & clusterManifestVersion) const
{
    std::wstring fileName(L"ClusterManifest.");
    fileName.append(clusterManifestVersion);
    fileName.append(L".xml");

    return Path::Combine(
        windowsFabRoot_, 
        fileName);
}
