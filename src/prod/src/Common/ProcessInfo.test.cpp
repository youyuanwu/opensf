// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ProcessInfo.h"
#include <cstdint>
#include <cstdlib>
#include <ktl.h>
#include <stddef.h>
#include <unistd.h>
#include "Common/StringLiteral.h"
#include <malloc.h>

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    Common::StringLiteral const TraceType("ProcessInfoTest");
    namespace ProcessInfoTest
    {

    static void Basic()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto pmi = ProcessInfo::GetSingleton();
        auto dataSize1 = pmi->RefreshDataSize();
        std::string summary;
        auto rss1 = pmi->GetRssAndSummary(summary);
        Trace.WriteInfo(TraceType, "{0}", summary);

        void* bs1 = malloc(32);
        expect(bs1 != nullptr) << fatal;
        KFinally([bs1] { free(bs1); });

        void* bs2 = malloc(256);
        expect(bs2 != nullptr) << fatal;
        KFinally([bs2] { free(bs2); });

        void* bs3 = malloc(1024);
        expect(bs3 != nullptr) << fatal;
        KFinally([bs3] { free(bs3); });

        void* bs4 = malloc(4096);
        expect(bs4 != nullptr) << fatal;
        KFinally([bs4] { free(bs4); });

        auto mallInfo = mallinfo();
        std::size_t largeBufSize = mallInfo.fordblks/* free bytes in heap*/ + 32*1024*1024;
        void* bl = malloc(largeBufSize);
        expect(bl != nullptr) << fatal;
        KFinally([bl] { free(bl); });

        // touch every page to trigger rss/workingSet increase
        char* str = (char*)bl;
        auto pageSize = getpagesize();
        for(unsigned int i = 0; i < largeBufSize; )
        {
            str[i] = (char)i;
            i += pageSize; 
        }

        auto dataSize2 = pmi->RefreshDataSize();
        auto rss2 = pmi->GetRssAndSummary(summary);
        Trace.WriteInfo(TraceType, "rss1= {0}, rss2= {1}", rss1, rss2); 
        Trace.WriteInfo(TraceType, "dataSize1 = {0}, dataSize2 = {1}", dataSize1, dataSize2);

        expect(dataSize1 <= dataSize2) << fatal;

        expect(rss1 <= rss2) << fatal; //assuming swapping is not happening

        Trace.WriteInfo(TraceType, "{0}", summary); 

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static const boost::ut::suite<"ProcessInfoTest"> tests = []
    {
        using boost::ut::operator""_test;
        "ProcessInfoTest/DataOnlyRefreshLeavesOtherCountersAlone"_test = []
        {
            ProcessInfo info;
            auto data = info.RefreshDataSize(0);
            expect(data > 0 && info.DataSize() == data);
            expect(info.VmSize() == 0 && info.Rss() == 0);

            std::string summary;
            data = info.GetDataSizeAndSummary(summary);
            expect(info.DataSize() == data && info.VmSize() >= data && info.Rss() > 0);
            expect(summary.contains(std::format("data = {}, vmSize = {}, vmPeak = ", data, info.VmSize())));
            expect(summary.contains(std::format(", rss = {}, rssPeak = ", info.Rss())));
        };

        "ProcessInfoTest/CurrentIds"_test = []
        {
            auto const processId = ProcessInfo::CurrentProcessId();
            auto const threadId = ProcessInfo::CurrentThreadId();
            expect(processId == static_cast<std::uint32_t>(getpid()));
            expect(threadId == static_cast<std::uint32_t>(gettid()));

            std::uint32_t workerProcessId = 0;
            std::uint32_t workerThreadId = 0;
            std::thread worker([&] {
                workerProcessId = ProcessInfo::CurrentProcessId();
                workerThreadId = ProcessInfo::CurrentThreadId();
            });
            worker.join();
            expect(workerProcessId == processId);
            expect(workerThreadId != 0 && workerThreadId != threadId);
        };
        "ProcessInfoTest/Basic"_test = Basic;
    };
    }
}
