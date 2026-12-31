// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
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

        static void Write(std::uint32_t color, std::wstring const & data);

    private:
        static Global<TraceConsoleSink> Singleton;

        friend Global<TraceConsoleSink> make_global<TraceConsoleSink>();
        TraceConsoleSink();

        void PrivateWrite(std::wstring const & data);
        void PrivateWrite(std::uint32_t color, std::wstring const & data);

        RealConsole console_;
        std::uint32_t color_;
        RwLock lock_;
    };
}
