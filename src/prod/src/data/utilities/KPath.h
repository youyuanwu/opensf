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
                /* [in] */ KStringView const & path1,
                /* [in] */ KStringView const & path2,
                /* [in] */ KAllocator & allocator);

            static void CombineInPlace(
                /* [in][out] */ KString & path,
                /* [in] */ KStringView const & otherPath);

            static KString::SPtr CreatePath(
                /* [in] */ KStringView const & path,
                /* [in] */ KAllocator & allocator);

#if !defined(PLATFORM_UNIX)
            static const KStringView GlobalDosDevicesNamespace;

            static bool StartsWithGlobalDosDevicesNamespace(
                /* [in] */ KStringView const & path);

            static ktl::StatusCode RemoveGlobalDosDevicesNamespaceIfExist(
                /* [in] */ KString const & directoryPath,
                /* [in] */ KAllocator & allocator,
                /* [out] */ KString::CSPtr & result) noexcept;
#endif
        };
    }
}
