// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Config.h"
#include "Common/FileConfigStore.h"

import std;
import boost.ut;
import opensf.common.formatting;
import opensf.failover.config;

using boost::ut::expect;
using boost::ut::fatal;

namespace FailoverManagerUnitTest
{
    using namespace Reliability;
    using namespace Common;

    using std::wstring;

    class TestRSConfig
    {
    };

    namespace TestRSConfigSuite
    {
    struct Cases : TestRSConfig
    {
        void SmokeRSConfig();
    };

    void Cases::SmokeRSConfig()
    {
        // Test loading config from string
        wstring configData =    L"[FailoverManager]\r\n"
                                L"    MaxActionsPerIteration = 512";

        std::shared_ptr<FileConfigStore> fileConfigPtr = std::make_shared<FileConfigStore>(configData, true);
        Config::SetConfigStore(fileConfigPtr);
        FailoverConfig::Test_Reset();
        FailoverConfig & config1 = FailoverConfig::GetConfig();

        expect(512 == config1.MaxActionsPerIteration) << fatal;

        config1.MaxActionsPerIteration = 233;
        expect(233 == config1.MaxActionsPerIteration) << fatal;
    }

    static const boost::ut::suite<"TestRSConfigSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestRSConfigSuite/SmokeRSConfig"_test = [] { Cases().SmokeRSConfig(); };
    };
    }
}
