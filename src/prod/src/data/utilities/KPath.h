// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace Utilities
    {
        class KPath
        {
        public:
            static KString::SPtr Combine(
                KStringView const & path1,
                KStringView const & path2,
                KAllocator & allocator);

            static void CombineInPlace(
                KString & path,
                KStringView const & otherPath);

            static KString::SPtr CreatePath(
                KStringView const & path,
                KAllocator & allocator);

#if !defined(PLATFORM_UNIX)
            static const KStringView GlobalDosDevicesNamespace;

            static bool StartsWithGlobalDosDevicesNamespace(
                KStringView const & path);

            static ktl::StatusCode RemoveGlobalDosDevicesNamespaceIfExist(
                KString const & directoryPath,
                KAllocator & allocator,
                KString::CSPtr & result) noexcept;
#endif
        };
    }
}
