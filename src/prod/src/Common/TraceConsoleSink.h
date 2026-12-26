// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <iosfwd>
#include "Common/Global.h"
#include "Common/LogLevel.h"
#include "Common/macro.h"
#include "Common/RwLock.h"
#if defined(PLATFORM_UNIX)
#include "Common/RealConsole.Linux.h"
#else
#include "Common/RealConsole.h"
#endif

namespace Common
{
    class TraceConsoleSink
    {
        DENY_COPY(TraceConsoleSink);

    public:
        static void Write(LogLevel::Enum level, std::wstring const & data);

        static void Write(DWORD color, std::wstring const & data);

    private:
        static Global<TraceConsoleSink> Singleton;

        friend Global<TraceConsoleSink> make_global<TraceConsoleSink>();
        TraceConsoleSink();

        void PrivateWrite(std::wstring const & data);
        void PrivateWrite(DWORD color, std::wstring const & data);

        RealConsole console_;
        DWORD color_;
        RwLock lock_;
    };
}
