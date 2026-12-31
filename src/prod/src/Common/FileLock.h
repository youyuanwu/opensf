// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <memory>
#include <string>
#include "Common/ErrorCode.h"
#include "Common/TimeSpan.h"

namespace Common
{
    struct FileLockState;

    template <bool IsReaderLock>
    class FileLock
    {
    public:
        explicit FileLock(std::wstring const & path);
        FileLock(FileLock const &) = delete;
        FileLock & operator=(FileLock const &) = delete;
        virtual ~FileLock();

        ErrorCode Acquire(TimeSpan timeout = TimeSpan::Zero);
        bool Release();

        static std::wstring Test_GetWriteInProgressMarkerPath(std::wstring const & path);

    protected:
        struct DirectLock {};
        FileLock(std::wstring const & path, DirectLock);

    private:
        std::wstring const path_;
        std::wstring const markerPath_;
        std::unique_ptr<FileLockState> state_;
    };

}
