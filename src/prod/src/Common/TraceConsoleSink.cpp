// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TraceConsoleSink.h"

#include "Common/Global.h"
#include "Common/LogLevel.h"
#include "Common/RwLock.h"

import std;

using namespace std;

namespace Common
{
    Global<TraceConsoleSink> TraceConsoleSink::Singleton = make_global<TraceConsoleSink>();

    TraceConsoleSink::TraceConsoleSink()
        :   console_(),
            color_(console_.Color())
    {
    }

    void TraceConsoleSink::Write(LogLevel::Enum level, std::wstring const & data)
    {
        AcquireWriteLock lock(Singleton->lock_);
        {
            if (level == LogLevel::Error || level == LogLevel::Critical)
            {
                Singleton->PrivateWrite(0x0c, data);
            }
            else if (level == LogLevel::Warning)
            {
                Singleton->PrivateWrite(0x0e, data);
            }
            else
            {
                Singleton->PrivateWrite(data);
            }
        }
    }
  
    void TraceConsoleSink::Write(std::uint32_t color, std::wstring const & data)
    {
        AcquireWriteLock lock(Singleton->lock_);
        {
            Singleton->PrivateWrite(color, data);
        }
    }

    void TraceConsoleSink::PrivateWrite(std::wstring const & data)
    {
        console_.WriteUnicodeBuffer(data);
        console_.WriteUnicodeBuffer({L"\r\n", 2});
        console_.Flush();
    }

    void TraceConsoleSink::PrivateWrite(std::uint32_t color, std::wstring const & data)
    {
        console_.SetColor(color);
        PrivateWrite(data);
        console_.SetColor(color_);
    }
}
