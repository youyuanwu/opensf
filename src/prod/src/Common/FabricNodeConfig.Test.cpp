// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FabricNodeConfig.h"
#include "Common/ConfigParameter.h"
#include "Common/ConfigSection.h"
#include "Common/ConfigSettings.h"
#include "Common/ConfigSettingsConfigStore.h"
#include "Common/DllConfig.h"
#include "Common/EventArgs.h"
#include "Common/TraceTaskCodes.h"
#include "Common/WaitHandle.h"

#include "Common/Config.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{

    class FabricNodeConfigTest : protected TextTraceComponent<Common::TraceTaskCodes::Common>
    {
    protected:
        FabricNodeConfigTest() { expect(Setup()) << fatal; }
        bool Setup();

        void CreateConfigSettings(std::wstring const & nodeVersion, /* [out] */ ConfigSettings & configSettings);
    };

    Common::StringLiteral const TraceType("NodeConfigTests");
    namespace NodeConfigTests
    {
    struct Cases : FabricNodeConfigTest
    {
        void VersionLoadTest();
        void VersionUpdateTest();
    };

    void Cases::VersionLoadTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
      
        ConfigSettings configSettings;
        std::wstring nodeVersionV1 = L"1.0.960.0:V1:0";

        this->CreateConfigSettings(nodeVersionV1, configSettings);

        auto configStore = std::make_shared<ConfigSettingsConfigStore>(configSettings);

        // create fabric node configuration using the config settings config store
        auto nodeConfig = std::make_shared<FabricNodeConfig>(configStore);

        // get the node version
        auto nodeVersion= nodeConfig->NodeVersion;
        WriteInfo(TraceType, "nodeConfig->NodeVersion = {0}", nodeVersion.ToString());
        
        // check if it is the same
        expect(nodeVersionV1 == nodeVersion.ToString()) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void Cases::VersionUpdateTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

         
          FabricVersionInstance updatedNodeVersion;
          std::shared_ptr<ConfigSettingsConfigStore> configStore;
          FabricNodeConfigSPtr nodeConfig;

        {
            std::wstring nodeVersionString = L"1.0.960.0:V1.100:100";
            ConfigSettings configSettings;
            this->CreateConfigSettings(nodeVersionString, configSettings);
        
            configStore = std::make_shared<ConfigSettingsConfigStore>(configSettings);
            nodeConfig = std::make_shared<FabricNodeConfig>(configStore);

            auto nodeVersion= nodeConfig->NodeVersion;
            WriteInfo(TraceType, "nodeConfig->NodeVersion = {0}", nodeVersion.ToString());
            expect(nodeVersionString == nodeVersion.ToString()) << fatal;
        }

        // register for configuration change notification
        auto waiter = std::make_shared<ManualResetEvent>(false);
        nodeConfig->NodeVersionEntry.AddHandler(
            [nodeConfig, waiter, &updatedNodeVersion] (EventArgs const &)
            {
                updatedNodeVersion = nodeConfig->NodeVersion;
                waiter->Set();
            });

        {
            waiter->Reset();

            // change config and instance
            std::wstring updatedNodeVersionString = L"1.0.960.0:V2.200:200";
            ConfigSettings updatedConfigSettings;
            this->CreateConfigSettings(updatedNodeVersionString, updatedConfigSettings);

            configStore->Update(updatedConfigSettings);
            expect(waiter->WaitOne(5000)) << fatal;

            WriteInfo(TraceType, "updatedNodeVersion = {0}", updatedNodeVersion.ToString());
            expect(updatedNodeVersionString == nodeConfig->NodeVersion.ToString()) << fatal;
        }
        
        {
            waiter->Reset();

            // change instance only
            std::wstring updatedNodeVersionString = L"1.0.960.0:V2.201:201";
            ConfigSettings updatedConfigSettings;
            this->CreateConfigSettings(updatedNodeVersionString, updatedConfigSettings);

            configStore->Update(updatedConfigSettings);
            expect(waiter->WaitOne(5000)) << fatal;

            WriteInfo(TraceType, "updatedNodeVersion = {0}", updatedNodeVersion.ToString());
            expect(updatedNodeVersionString == nodeConfig->NodeVersion.ToString()) << fatal;
        }
        
        {
            waiter->Reset();

            // change code 
            std::wstring updatedNodeVersionString = L"1.0.961.0:V2.202:202";
            ConfigSettings updatedConfigSettings;
            this->CreateConfigSettings(updatedNodeVersionString, updatedConfigSettings);

            configStore->Update(updatedConfigSettings);
            expect(waiter->WaitOne(5000)) << fatal;

            WriteInfo(TraceType, "updatedNodeVersion = {0}", updatedNodeVersion.ToString());
            expect(updatedNodeVersionString == nodeConfig->NodeVersion.ToString()) << fatal;
        }
        
        {
            waiter->Reset();

            // change code 
            std::wstring updatedNodeVersionString = L"2.0.961.0:V2.204:204";
            ConfigSettings updatedConfigSettings;
            this->CreateConfigSettings(updatedNodeVersionString, updatedConfigSettings);

            configStore->Update(updatedConfigSettings);
            expect(waiter->WaitOne(5000)) << fatal;

            WriteInfo(TraceType, "updatedNodeVersion = {0}", updatedNodeVersion.ToString());
            expect(updatedNodeVersionString == nodeConfig->NodeVersion.ToString()) << fatal;
        }
        
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static const boost::ut::suite<"NodeConfigTests"> tests = []
    {
        using boost::ut::operator""_test;
        "NodeConfigTests/VersionLoadTest"_test = [] { Cases().VersionLoadTest(); };
        "NodeConfigTests/VersionUpdateTest"_test = [] { Cases().VersionUpdateTest(); };
    };
    }

    void FabricNodeConfigTest::CreateConfigSettings(std::wstring const & nodeVersion, /* [out] */ ConfigSettings & configSettings)
    {
         // create configuration settings store
        ConfigSection fabricNodeConfigSection;
        fabricNodeConfigSection.Name = L"FabricNode";
        
        ConfigParameter nodeVersionParam;
        nodeVersionParam.Name = L"NodeVersion";
        nodeVersionParam.Value = nodeVersion;
        fabricNodeConfigSection.Parameters[nodeVersionParam.Name] = nodeVersionParam;
        
        configSettings.Sections[fabricNodeConfigSection.Name] = fabricNodeConfigSection;
        WriteInfo(TraceType, "Configuration Settings: {0}", configSettings);
    }
    bool FabricNodeConfigTest::Setup()
    {
        // ensures that the trace settings are loaded from the default configuration store
        DllConfig::GetConfig();

        return true;
    }
}
