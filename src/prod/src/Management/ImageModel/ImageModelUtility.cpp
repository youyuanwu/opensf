// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Directory.h"

import std;
import opensf.common.formatting;
import opensf.imagemodel;
import opensf.imagemodel.names;

using namespace Common;
using namespace Management;
using namespace ImageModel;

std::vector<std::wstring> ImageModelUtility::GetArchiveFiles(
    std::wstring const & folder,
    bool fullPath,
    bool topDirOnly)
{
    return Directory::GetFiles(
        folder,
        wformatString("*.{0}", *FileNamePattern::ArchiveExtension),
        fullPath,
        topDirOnly);
}

bool ImageModelUtility::IsArchiveFile(
    std::wstring const & fileName)
{
    return FileNamePattern::IsArchiveFile(fileName);
}

std::wstring ImageModelUtility::GetSubPackageArchiveFileName(
    std::wstring const & packageFolderName)
{
    return FileNamePattern::GetSubPackageArchiveFileName(packageFolderName);
}

std::wstring ImageModelUtility::GetSubPackageExtractedFolderName(
    std::wstring const & archiveFileName)
{
    return FileNamePattern::GetSubPackageExtractedFolderName(archiveFileName);
}
