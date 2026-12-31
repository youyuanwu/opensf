// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ProcessInfo.h"
#include <fcntl.h>
#include <stddef.h>
#include <unistd.h>
#include "Common/AssertWF.h"
#include "Common/Global.h"

import std;
import opensf.common.formatting;
import opensf.os.error;
import opensf.os.process;

using namespace Common;

namespace
{
    std::size_t ReadNumber(std::string_view & fields)
    {
        auto start = fields.find_first_not_of(" \t");
        Invariant(start != std::string_view::npos);
        std::size_t value = 0;
        auto [end, error] = std::from_chars(fields.data() + start, fields.data() + fields.size(), value);
        Invariant(error == std::errc{});
        fields.remove_prefix(end - fields.data());
        return value;
    }

    struct PageCounts
    {
        std::size_t vm;
        std::size_t rss;
        std::size_t data;
    };

    PageCounts ReadStatm(int fd)
    {
        char buf[256];
        auto len = pread(fd, buf, sizeof(buf), 0);
        Invariant(len > 0);
        std::string_view fields(buf, static_cast<std::size_t>(len));
        auto vm = ReadNumber(fields);
        auto rss = ReadNumber(fields);
        // /proc/self/statm: size resident shared text lib data dt
        for (int i = 0; i < 3; ++i) ReadNumber(fields);
        return {vm, rss, ReadNumber(fields)};
    }
}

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
    : proc_self_statm_fd_(open("/proc/self/statm", O_RDONLY))
    , pageSize_()
    , vmSize_()
    , rss_()
    , dataSize_()
{
    ASSERT_IF(proc_self_statm_fd_ < 0, "open(/proc/self/statm) failed: {0}", opensf::os::errno_code().value());
    pageSize_ = getpagesize();
}

ProcessInfo::~ProcessInfo()
{
    close(proc_self_statm_fd_);
}

std::size_t ProcessInfo::RefreshDataSize()
{
    dataSize_ = ReadStatm(proc_self_statm_fd_).data * pageSize_;
    return dataSize_;
}

void ProcessInfo::RefreshAll()
{
    auto pages = ReadStatm(proc_self_statm_fd_);
    read_proc_self_status();

    vmSize_ = pages.vm * pageSize_;
    rss_ = pages.rss * pageSize_;
    dataSize_ = pages.data * pageSize_;
}

void ProcessInfo::read_proc_self_status()
{
    std::ifstream status("/proc/self/status");
    std::string line;
    bool haveVmPeak = false, haveRssPeak = false, haveThreads = false;
    while (getline(status, line))
    {
        std::string_view fields(line);
        auto colon = fields.find(':');
        if (colon == std::string_view::npos) continue;
        auto key = fields.substr(0, colon);
        fields.remove_prefix(colon + 1);
        if (key == "VmPeak")
        {
            vmPeak_ = ReadNumber(fields) * 1024;
            haveVmPeak = true;
        }
        else if (key == "VmHWM")
        {
            rssPeak_ = ReadNumber(fields) * 1024;
            haveRssPeak = true;
        }
        else if (key == "Threads")
        {
            threadCount_ = static_cast<unsigned int>(ReadNumber(fields));
            haveThreads = true;
        }
        if (haveVmPeak && haveRssPeak && haveThreads) return;
    }
    Assert::CodingError("Failed to read memory and thread counts from /proc/self/status");
}

std::size_t ProcessInfo::GetRssAndSummary(std::string& summary)
{
    RefreshAll();
    auto rss = rss_;

    summary = GenerateSummaryString(threadCount_, dataSize_, vmSize_, vmPeak_, rss, rssPeak_);
    return rss; 
}

std::size_t ProcessInfo::GetDataSizeAndSummary(std::string & summary)
{
    RefreshAll();
    auto dataSize = dataSize_;

    summary = GenerateSummaryString(threadCount_, dataSize, vmSize_, vmPeak_, rss_, rssPeak_);
    return dataSize;
}

std::string ProcessInfo::GenerateSummaryString(
    unsigned int thrCount,
    std::size_t dataSize,
    std::size_t vmSize,
    std::size_t vmPeak,
    std::size_t rss,
    std::size_t rssPeak)
{
    std::string summary;
    StringWriterA sw(summary);
    sw.WriteLine(
        "threads = {0}, virtual memory: data = {1}, vmSize = {2}, vmPeak = {3}, rss = {4}, rssPeak = {5}",
        thrCount,
        dataSize ,
        vmSize,
        vmPeak,
        rss,
        rssPeak);

//    Disable the following as it is not supported by jemalloc
//    auto mallocInfoFile = tmpfile(); //use tmpfile as malloc_info output can be quite large
//    KFinally([=] { if (mallocInfoFile) fclose(mallocInfoFile); });
//    if (!mallocInfoFile)
//    {
//        Trace.WriteError(TraceType, "tmpfile failed: {0}", errno);
//        return summary;
//    }
//
//    auto retval = malloc_info(0, mallocInfoFile);
//    if (retval)
//    {
//        Trace.WriteError(TraceType, "malloc_info failed: {0}", errno);
//        return summary;
//    }
//
//    retval = fflush(mallocInfoFile);
//    if (retval)
//    {
//        Trace.WriteError(TraceType, "fflush failed: {0}", errno);
//        return summary;
//    }
//
//    struct stat statSt = {};
//    retval = fstat(fileno(mallocInfoFile), &statSt);
//    if (retval)
//    {
//        Trace.WriteError(TraceType, "fstat failed: {0}", errno);
//        return summary;
//    }
//
//    char buf[1024];
//    int seekOffset = -1 * std::min((size_t)(statSt.st_size), sizeof(buf) - 1);
//    retval = fseek(mallocInfoFile, seekOffset, SEEK_END);
//    if (retval)
//    {
//        Trace.WriteError(TraceType, "fseek failed: {0}", errno);
//        return summary;
//    }
//
//    auto read = fread(buf, 1, sizeof(buf) - 1, mallocInfoFile); 
//    buf[read] = 0;
//    if (!read)
//    {
//        return summary;
//    }
//
//    char* marker = "</heap>";
//    char* ptr = buf;
//    for(;;)
//    {
//        char* newPtr = strstr(ptr, marker);
//        if (!newPtr) break;
//        ptr = newPtr + sizeof(marker);
//    }
//
//    sw.WriteLine("<malloc> // free = \"fast\" + \"rest\"");
//    sw.Write("{0}", ptr);

    return summary;
}
