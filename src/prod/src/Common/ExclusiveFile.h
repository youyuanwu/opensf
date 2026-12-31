// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/FileLock.h"

namespace Common
{
    class ExclusiveFile final : public FileLock<false>
    {
    public:
        explicit ExclusiveFile(std::wstring const & path) : FileLock(path, DirectLock{}) {}
    };
}
