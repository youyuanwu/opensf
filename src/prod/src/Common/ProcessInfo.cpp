// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ProcessInfo.h"
#include "Common/AssertWF.h"
#include "Common/Global.h"

import std;
import opensf.common.formatting;
import opensf.os.error;
import opensf.os.process;
import opensf.os.process_metrics;

using namespace Common;

struct ProcessInfo::State
{
    opensf::os::process_metrics_reader reader;
    opensf::os::process_metrics metrics{};

    std::size_t RefreshDataSize(std::optional<std::size_t> lastSample)
    {
        auto size = reader.data_size();
        if (!size)
        {
            if (lastSample && size.error().category() == opensf::os::windows_error_code(0).category())
                return *lastSample;
            Assert::CodingError("Failed to read process data size: {0}", size.error().value());
        }
        metrics.data_size = *size;
        return *size;
    }
};

std::uint32_t ProcessInfo::CurrentProcessId() noexcept
{
    return opensf::os::process_id();
}

std::uint32_t ProcessInfo::CurrentThreadId() noexcept
{
    return static_cast<std::uint32_t>(opensf::os::thread_id());
}

ProcessInfo* ProcessInfo::GetSingleton()
{
    static auto singleton = make_global<ProcessInfo>();
    return singleton.get();
}

ProcessInfo::ProcessInfo()
    : state_(std::make_unique<State>())
{
    if (auto error = state_->reader.open()) { Assert::CodingError("Failed to open process metrics: {0}", error.value()); }
}

ProcessInfo::~ProcessInfo() = default;

std::size_t ProcessInfo::DataSize() const { return state_->metrics.data_size; }
std::size_t ProcessInfo::Rss() const { return state_->metrics.resident_size; }
std::size_t ProcessInfo::VmSize() const { return state_->metrics.virtual_size; }

std::size_t ProcessInfo::RefreshDataSize()
{
    return state_->RefreshDataSize(std::nullopt);
}

std::size_t ProcessInfo::RefreshDataSize(std::size_t lastSample)
{
    return state_->RefreshDataSize(lastSample);
}

void ProcessInfo::RefreshAll()
{
    auto metrics = state_->reader.read();
    if (!metrics) { Assert::CodingError("Failed to read process metrics: {0}", metrics.error().value()); }
    state_->metrics = *metrics;
}

std::size_t ProcessInfo::GetRssAndSummary(std::string& summary)
{
    RefreshAll();
    summary = GenerateSummaryString();
    return Rss();
}

std::size_t ProcessInfo::GetDataSizeAndSummary(std::string & summary)
{
    RefreshAll();
    summary = GenerateSummaryString();
    return DataSize();
}

std::string ProcessInfo::GenerateSummaryString() const
{
    std::string summary;
    StringWriterA sw(summary);
    auto const & metrics = state_->metrics;
    sw.WriteLine(
        "threads = {0}, virtual memory: data = {1}, vmSize = {2}, vmPeak = {3}, rss = {4}, rssPeak = {5}",
        metrics.thread_count,
        metrics.data_size,
        metrics.virtual_size,
        metrics.peak_virtual_size,
        metrics.resident_size,
        metrics.peak_resident_size);

    return summary;
}
