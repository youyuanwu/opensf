// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "UtilityBase.h"
#include "KPath.h"

import std;

using namespace Data::Utilities;

#if !defined(PLATFORM_UNIX)
const KStringView KPath::GlobalDosDevicesNamespace(L"\\??\\");
#endif

KString::SPtr KPath::Combine(
    /* [in] */ KStringView const & path1,
    /* [in] */ KStringView const & path2,
    /* [in] */ KAllocator & allocator)
{
    ASSERT_IF(path1.IsNull(), "Path::Combine: Path1 must not be null");
    ASSERT_IF(path2.IsNull(), "Path::Combine: Path2 must not be null");

    KString::SPtr newPath;
    ktl::StatusCode status = KString::Create(newPath, allocator, path1);
    THROW_ON_FAILURE(status);

    if (path2.IsEmpty())
    {
        return newPath;
    }

    if (!path1.IsEmpty() && path1[path1.Length() - 1] != KVolumeNamespace::PathSeparatorChar)
    {
        bool boolStatus = newPath->Concat(KVolumeNamespace::PathSeparator);
        ASSERT_IFNOT(boolStatus, "Path::Combine concat failed.");
    }

    bool boolStatus = newPath->Concat(path2);
    ASSERT_IFNOT(boolStatus, "Path::Combine concat failed.");
    
    return std::move(newPath);
}

void KPath::CombineInPlace(
    /* [in][out] */ KString & path1,
    /* [in] */ KStringView const & path2)
{
    ASSERT_IF(path1.IsNull(), "Path::Combine: Path1 must not be null");
    ASSERT_IF(path2.IsNull(), "Path::Combine: Path2 must not be null");

    if (path2.IsEmpty())
    {
        return;
    }

    if (!path1.IsEmpty() && path1[path1.Length() - 1] != KVolumeNamespace::PathSeparatorChar)
    {
        bool boolStatus = path1.Concat(KVolumeNamespace::PathSeparator);
        ASSERT_IFNOT(boolStatus, "Path::Combine concat failed.");
    }

    bool boolStatus = path1.Concat(path2);
    ASSERT_IFNOT(boolStatus, "Path::Combine concat failed.");

    return;
}

KString::SPtr KPath::CreatePath(
    /* [in] */ KStringView const & path,
    /* [in] */ KAllocator & allocator)
{
    ASSERT_IF(path.IsNull() || path.IsEmpty(), "Path must not be null");

    KString::SPtr result = nullptr;
#if !defined(PLATFORM_UNIX)
    bool startsWithGCN = StartsWithGlobalDosDevicesNamespace(path);
    if (startsWithGCN == false)
    {
        result = KPath::Combine(GlobalDosDevicesNamespace, path, allocator);
    }
    else 
    {
        ktl::StatusCode status = KString::Create(result, allocator, path);
        THROW_ON_FAILURE(status);
    }
#else
    ktl::StatusCode status = KString::Create(result, allocator, path);
    THROW_ON_FAILURE(status);
#endif

    return result;
}

#if !defined(PLATFORM_UNIX)
bool KPath::StartsWithGlobalDosDevicesNamespace(
    /* [in] */ KStringView const & path)
{
    ASSERT_IF(path.IsNull(), "Path must not be null");

    if (path.Length() < 4)
    {
        return false;
    }

    return path[0] == KVolumeNamespace::PathSeparatorChar &&  path[1] == L'?'  &&  path[2] == L'?'  &&  path[3] == KVolumeNamespace::PathSeparatorChar;
}

ktl::StatusCode KPath::RemoveGlobalDosDevicesNamespaceIfExist(
    /* [in] */ KString const & directoryPath,
    /* [in] */ KAllocator & allocator,
    /* [out] */ KString::CSPtr & result) noexcept
{
    std::uint32_t pos = 0;
    bool exist = directoryPath.Search(GlobalDosDevicesNamespace, pos);
    if (pos == 0 && exist)
    {
        std::uint32_t prefixLength = GlobalDosDevicesNamespace.Length();
        std::uint32_t dirLength = directoryPath.Length();

        KString::SPtr newPath = nullptr;
        ktl::StatusCode status = KString::Create(
            newPath,
            allocator,
            directoryPath.SubString(prefixLength, dirLength - prefixLength));

        result = ktl::status::succeeded(status) ? std::move(newPath.RawPtr()) : nullptr;
        return status;
    }

    result = &directoryPath;
    return STATUS_SUCCESS;
}
#endif
