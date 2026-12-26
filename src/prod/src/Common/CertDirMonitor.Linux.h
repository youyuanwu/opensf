// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>
#include <aio.h>
#include <signal.h>
#include "Common/ByteBuffer.h"
#include "Common/ErrorCode.h"
#include "Common/macro.h"
#include "Common/TextTraceComponent.h"
#include "Common/TraceTaskCodes.h"

namespace Common
{
    class CertDirMonitor : TextTraceComponent<TraceTaskCodes::Common>
    {
    DENY_COPY(CertDirMonitor)

    public:
        static const char     *CertFileExtsA[];
        static const wchar_t  *CertFileExtsW[];
        static const int NrCertFileExts;

    public:
        static CertDirMonitor & GetSingleton();
        CertDirMonitor();

        ErrorCode StartWatch(const std::string &srcPath, const std::string &destPath);
        ErrorCode StopWatch();

    private:
        std::wstring srcPath_;
        std::wstring destPath_;
        int wd_;

    private:
        void WaitForNextChange();
        void RetryWithDelay();
        static void OnAioComplete(sigval_t sigval);
        void ProcessNotifications();
        bool IsCertFile(const std::string &fileName);

        int inotifyFd_;
        struct aiocb aiocb_;
        ByteBuffer eventBuffer_;
    };
}
