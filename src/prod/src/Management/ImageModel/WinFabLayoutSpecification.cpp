// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/FabricCodeVersion.h"
#include "Common/FabricEnvironment.h"
#include "Common/Global.h"
#include "Common/Path.h"
#include "Common/Utility.h"

import std;
import opensf.common.formatting;
import opensf.imagemodel;

using namespace Common;
using namespace Management;
using namespace ImageModel;

GlobalWString WinFabStoreLayoutSpecification::WindowsFabricStore = make_global<std::wstring>(L"WindowsFabricStore");

WinFabStoreLayoutSpecification::WinFabStoreLayoutSpecification()
	: windowsFabRoot_(WindowsFabricStore)
{
}

WinFabStoreLayoutSpecification::WinFabStoreLayoutSpecification(std::wstring const & storeRoot)
	: windowsFabRoot_(Path::Combine(storeRoot, *WindowsFabricStore))
{
}

std::wstring WinFabStoreLayoutSpecification::GetPatchFile(std::wstring const & version) const
{
    return Path::Combine(
        windowsFabRoot_, 
        GetPatchFileName(version, false));
}

std::wstring WinFabStoreLayoutSpecification::GetCabPatchFile(std::wstring const & version) const
{
    return Path::Combine(
        windowsFabRoot_, 
        GetPatchFileName(version, true));
}


std::wstring WinFabStoreLayoutSpecification::GetPatchFileName(std::wstring const & version, bool useCabFile)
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

std::wstring WinFabStoreLayoutSpecification::GetCodePackageFolder(std::wstring const & version) const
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

std::wstring WinFabStoreLayoutSpecification::GetClusterManifestFile(std::wstring const & clusterManifestVersion) const
{
    return Path::Combine(
        windowsFabRoot_, 
        GetClusterManifestFileName(clusterManifestVersion));
}

std::wstring WinFabStoreLayoutSpecification::GetClusterManifestFileName(std::wstring const & clusterManifestVersion)
{
    std::wstring cmName(L"ClusterManifest.");
    cmName.append(clusterManifestVersion);
    cmName.append(L".xml");

    return cmName;
}
