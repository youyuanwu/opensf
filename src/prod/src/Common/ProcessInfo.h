// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <stddef.h>
#include "Common/macro.h"

namespace Common
{
    class ProcessInfo
    {
        DENY_COPY(ProcessInfo);
    public:
        ProcessInfo();
        ~ProcessInfo();

        static std::uint32_t CurrentProcessId() noexcept;
        static std::uint32_t CurrentThreadId() noexcept;

        void RefreshAll();

        size_t RefreshDataSize();
        // Keep the caller's last sample on a failed Windows counter query, not on a Linux read error.
        size_t RefreshDataSize(size_t lastSample);
        size_t DataSize() const;
        size_t GetDataSizeAndSummary(std::string & summary);

        size_t Rss() const;
        size_t GetRssAndSummary(std::string & summary);

        size_t VmSize() const;

        static ProcessInfo* GetSingleton();

    private:
        std::string GenerateSummaryString() const;

        struct State;
        std::unique_ptr<State> state_;
    };
}
