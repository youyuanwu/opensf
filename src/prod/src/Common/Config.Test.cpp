// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Config.h"
#include <FabricCommon_.h>
#include <windows.h>
#include "Common/ComConfigStore.h"
#include "Common/ComPointer.h"
#include "Common/ComponentConfig.h"
#include "Common/ComProxyConfigStore.h"
#include "Common/ComUnknownBase.h"
#include "Common/ComUtility.h"
#include "Common/ConfigEntryUpgradePolicy.h"
#include "Common/ConfigParameter.h"
#include "Common/ConfigSection.h"
#include "Common/ConfigSettings.h"
#include "Common/ConfigSettingsConfigStore.h"
#include "Common/ConfigStore.h"
#include "Common/Environment.h"
#include "Common/EventArgs.h"
#include "Common/FabricVersionInstance.h"
#include "Common/StringCollection.h"
#include "Common/TimeSpan.h"
#include "Common/WaitHandle.h"
#include "Common/X509StoreLocation.h"

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using Common::Environment;
using Common::StringCollection;
using Common::TimeSpan;
using namespace std;
using namespace Common;

namespace
{
    const wstring TransportSection = L"Transport";
    const wstring MaxHopKey = L"MaxHop";
    const wstring MessageTimeoutKey = L"MessageTimeout";
    const wstring TcpTransportDefaultHostKey = L"TcpTransportDefaultHost";
}

class ConfigForUpdateTest : ComponentConfig
{
    DECLARE_COMPONENT_CONFIG(ConfigForUpdateTest, "ConfigForUpdateTest")

    TEST_CONFIG_ENTRY(wstring, L"section1", key11, L"", Common::ConfigEntryUpgradePolicy::Dynamic);
    TEST_CONFIG_ENTRY(wstring, L"section1", key12, L"", Common::ConfigEntryUpgradePolicy::Static);
    TEST_CONFIG_ENTRY(wstring, L"section2", key21, L"", Common::ConfigEntryUpgradePolicy::Dynamic);
    TEST_CONFIG_ENTRY(wstring, L"section2", key22, L"", Common::ConfigEntryUpgradePolicy::Dynamic);
};

class ReplaceConfigStoreInThisScope
{
public:
    ReplaceConfigStoreInThisScope(ConfigStoreSPtr const & configStore) : savedStore_(Config::Test_DefaultConfigStore())
    {
        Config::SetConfigStore(configStore);
    }

    ~ReplaceConfigStoreInThisScope()
    {
        Config::SetConfigStore(savedStore_);
    }

private:
    ConfigStoreSPtr savedStore_;
};

Common::StringLiteral const TraceType("ConfigTests");
namespace ConfigTests
{

static void ParseStringBackedValues()
{
    string text;
    expect(Config::TryParse(text, L"local")) << fatal;
    expect(text == "local");

    bool enabled = false;
    expect(Config::TryParse(enabled, L"TrUe")) << fatal;
    expect(enabled);
    expect(Config::TryParse(enabled, L"1")) << fatal;
    expect(!enabled);

    StringCollection values;
    expect(Config::TryParse(values, L"one,,two,")) << fatal;
    expect((values == StringCollection{L"one", L"two"}));

    auto location = X509StoreLocation::CurrentUser;
    expect(Config::TryParse(location, L"localmachine")) << fatal;
    expect(location == X509StoreLocation::LocalMachine);
    expect(X509StoreLocation::ToPublic(location) == FABRIC_X509_STORE_LOCATION_LOCALMACHINE);
    expect(!Config::TryParse(location, L"unknown"));
}

static void ParseNumericFields()
{
    double ratio;
    expect(Config::TryParse(ratio, L" +1.25e-1 ") && ratio == 0.125);
    expect(!Config::TryParse(ratio, L"0.5 extra"));
    expect(!Config::TryParse(ratio, L"NaN"));

    TimeSpan timeout;
    expect(Config::TryParse(timeout, L"1.5") && timeout == TimeSpan::FromMilliseconds(1500));
    expect(!Config::TryParse(timeout, L"1.5s"));
    expect(!Config::TryParse(timeout, L"invalid"));
}

static void ParseFabricVersionInstance()
{
    FabricVersionInstance version;
    expect(Config::TryParse(version, L"1.2.3.4:config:42")) << fatal;
    expect(version.ToString() == L"1.2.3.4:config:42") << fatal;
    expect(!Config::TryParse(version, L"1.2.3.4:config:invalid")) << fatal;
}

static void UpdateTestWithSectionAddingAndRemoving()
{
    Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

    ConfigSettings configSettings;
    {
        ConfigParameter parameter11;
        parameter11.Name = L"key11";
        parameter11.Value = L"value11";

        ConfigParameter parameter12;
        parameter12.Name = L"key12";
        parameter12.Value = L"value12";

        ConfigSection section1;
        section1.Name = L"section1";
        section1.Parameters[parameter11.Name] = parameter11;
        section1.Parameters[parameter12.Name] = parameter12;

        ConfigParameter parameter21;
        parameter21.Name = L"key21";
        parameter21.Value = L"value21";

        ConfigParameter parameter22;
        parameter22.Name = L"key22";
        parameter22.Value = L"value22";

        ConfigSection section2;
        section2.Name = L"section2";
        section2.Parameters[parameter21.Name] = parameter21;
        section2.Parameters[parameter22.Name] = parameter22;

        configSettings.Sections[section1.Name] = section1;
        configSettings.Sections[section2.Name] = section2;

        Trace.WriteInfo(TraceType, "initial config settings: {0}", configSettings);
    }

    // Set up ComProxyConfigStore
    shared_ptr<ConfigSettingsConfigStore> configSettingsConfigStoreSPtr = make_shared<ConfigSettingsConfigStore>(configSettings);
    auto comProxyConfigStoreSPtr = ComProxyConfigStore::Create(
        [configSettingsConfigStoreSPtr](REFIID riid, IFabricConfigStoreUpdateHandler * updateHandler, void ** configStore)->HRESULT
        {
            ComPointer<IFabricConfigStoreUpdateHandler> updateHandlerCPtr;
            if (updateHandler)
            {
                updateHandlerCPtr.SetAndAddRef(updateHandler);
            }
            ComPointer<ComConfigStore> store = make_com<ComConfigStore>(configSettingsConfigStoreSPtr, updateHandlerCPtr);
            return ComUtility::OnPublicApiReturn(store->QueryInterface(riid, reinterpret_cast<void**>(configStore)));
        });
    comProxyConfigStoreSPtr->SetIgnoreUpdateFailures(true);

    ReplaceConfigStoreInThisScope replaceConfigStoreInThisScope(comProxyConfigStoreSPtr);
    ConfigSettings newConfigSettings;
    {
        ConfigParameter parameter11;
        parameter11.Name = L"key11";
        parameter11.Value = L"value11new";

        ConfigParameter parameter13;
        parameter13.Name = L"key13";
        parameter13.Value = L"value13";

        ConfigParameter parameter14;
        parameter14.Name = L"key14";
        parameter14.Value = L"value14";

        ConfigSection section1;
        section1.Name = L"section1";
        section1.Parameters[parameter11.Name] = parameter11;
        section1.Parameters[parameter13.Name] = parameter13;
        section1.Parameters[parameter14.Name] = parameter14;

        ConfigParameter parameter31;
        parameter31.Name = L"key31";
        parameter31.Value = L"value31";

        ConfigParameter parameter32;
        parameter32.Name = L"key32";
        parameter32.Value = L"value32";

        ConfigSection section3;
        section3.Name = L"section3";
        section3.Parameters[parameter31.Name] = parameter31;
        section3.Parameters[parameter32.Name] = parameter32;

        newConfigSettings.Sections[section1.Name] = section1;
        newConfigSettings.Sections[section3.Name] = section3;

        Trace.WriteInfo(TraceType, "new config settings: {0}", newConfigSettings);
    }

    // Register update handlers
    ConfigForUpdateTest testConfig;
    AutoResetEvent key11Updated(false);
    testConfig.key11Entry.AddHandler(
        [&testConfig, &key11Updated] (EventArgs const &)
        {
            expect(testConfig.key11 == L"value11new") << fatal;
            key11Updated.Set();
        });

    bool key12Updated = false;
    testConfig.key12Entry.AddHandler(
        [&testConfig, &key12Updated] (EventArgs const &)
        {
            key12Updated = true;
        });

    AutoResetEvent key21Updated(false);
    testConfig.key21Entry.AddHandler(
        [&testConfig, &key21Updated] (EventArgs const &)
        {
            expect(testConfig.key21 == L"") << fatal;
            key21Updated.Set();
        });

    AutoResetEvent key22Updated(false);
    testConfig.key22Entry.AddHandler(
        [&testConfig, &key22Updated] (EventArgs const &)
        {
            expect(testConfig.key22 == L"") << fatal;
            key22Updated.Set();
        });

    // Trigger config updates
    auto updateSuccess = configSettingsConfigStoreSPtr->Update(newConfigSettings);

    expect(key11Updated.WaitOne(TimeSpan::FromSeconds(5))) << fatal;
    expect(key21Updated.WaitOne(TimeSpan::FromSeconds(5))) << fatal;
    expect(key22Updated.WaitOne(TimeSpan::FromSeconds(5))) << fatal;

    Trace.WriteInfo(TraceType, "key11 = {0}", testConfig.key11);
    Trace.WriteInfo(TraceType, "key12 = {0}", testConfig.key12);
    Trace.WriteInfo(TraceType, "key21 = {0}", testConfig.key21);
    Trace.WriteInfo(TraceType, "key22 = {0}", testConfig.key22);

    expect(!updateSuccess) << fatal;
    expect(!key12Updated) << fatal;
    expect(testConfig.key12 == L"") << fatal;

    Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
}

static void BasicUpdatetest()
{
    Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

    ConfigSettings configSettings;
    {
        ConfigParameter parameter11;
        parameter11.Name = L"key11";
        parameter11.Value = L"value11";

        ConfigParameter parameter12;
        parameter12.Name = L"key12";
        parameter12.Value = L"value12";

        ConfigSection section1;
        section1.Name = L"section1";
        section1.Parameters[parameter11.Name] = parameter11;
        section1.Parameters[parameter12.Name] = parameter12;

        ConfigParameter parameter21;
        parameter21.Name = L"key21";
        parameter21.Value = L"value21";

        ConfigParameter parameter22;
        parameter22.Name = L"key22";
        parameter22.Value = L"value22";

        ConfigSection section2;
        section2.Name = L"section2";
        section2.Parameters[parameter21.Name] = parameter21;
        section2.Parameters[parameter22.Name] = parameter22;

        configSettings.Sections[section1.Name] = section1;
        configSettings.Sections[section2.Name] = section2;

        Trace.WriteInfo(TraceType, "initial config settings: {0}", configSettings);
    }

    // Set up ComProxyConfigStore
    shared_ptr<ConfigSettingsConfigStore> configSettingsConfigStoreSPtr = make_shared<ConfigSettingsConfigStore>(configSettings);
    auto comProxyConfigStoreSPtr = ComProxyConfigStore::Create(
        [configSettingsConfigStoreSPtr](REFIID riid, IFabricConfigStoreUpdateHandler * updateHandler, void ** configStore)->HRESULT
        {
            ComPointer<IFabricConfigStoreUpdateHandler> updateHandlerCPtr;
            if (updateHandler)
            {
                updateHandlerCPtr.SetAndAddRef(updateHandler);
            }
            ComPointer<ComConfigStore> store = make_com<ComConfigStore>(configSettingsConfigStoreSPtr, updateHandlerCPtr);
            return ComUtility::OnPublicApiReturn(store->QueryInterface(riid, reinterpret_cast<void**>(configStore)));
        });
    configSettingsConfigStoreSPtr->SetIgnoreUpdateFailures(true);

    ReplaceConfigStoreInThisScope replaceConfigStoreInThisScope(comProxyConfigStoreSPtr);

    ConfigSettings newConfigSettings;
    {
        ConfigParameter parameter11;
        parameter11.Name = L"key11";
        parameter11.Value = L"value11new";

        ConfigParameter parameter12;
        parameter12.Name = L"key12";
        parameter12.Value = L"value12new";

        ConfigSection section1;
        section1.Name = L"section1";
        section1.Parameters[parameter11.Name] = parameter11;
        section1.Parameters[parameter12.Name] = parameter12;

        ConfigParameter parameter21;
        parameter21.Name = L"key21";
        parameter21.Value = L"value21";

        ConfigParameter parameter22;
        parameter22.Name = L"key22";
        parameter22.Value = L"value22new";

        ConfigSection section2;
        section2.Name = L"section2";
        section2.Parameters[parameter21.Name] = parameter21;
        section2.Parameters[parameter22.Name] = parameter22;

        newConfigSettings.Sections[section1.Name] = section1;
        newConfigSettings.Sections[section2.Name] = section2;

        Trace.WriteInfo(TraceType, "new config settings: {0}", newConfigSettings);
    }

    // Register update handlers
    ConfigForUpdateTest testConfig;
    AutoResetEvent key11Updated(false);
    testConfig.key11Entry.AddHandler(
        [&testConfig, &key11Updated] (EventArgs const &)
        {
            expect(testConfig.key11 == L"value11new") << fatal;
            key11Updated.Set();
        });

    bool key12Updated = false;
    testConfig.key12Entry.AddHandler(
        [&testConfig, &key12Updated] (EventArgs const &)
        {
            key12Updated = true;
        });

    bool key21Updated = false;
    testConfig.key21Entry.AddHandler(
        [&testConfig, &key21Updated] (EventArgs const &)
        {
            key21Updated = true;
        });

    AutoResetEvent key22Updated(false);
    testConfig.key22Entry.AddHandler(
        [&testConfig, &key22Updated] (EventArgs const &)
        {
            expect(testConfig.key22 == L"value22new") << fatal;
            key22Updated.Set();
        });

    // Trigger config updates
    auto updateSuccess = configSettingsConfigStoreSPtr->Update(newConfigSettings);

    expect(key11Updated.WaitOne(TimeSpan::FromSeconds(10))) << fatal;
    expect(key22Updated.WaitOne(TimeSpan::FromSeconds(10))) << fatal;

    Trace.WriteInfo(TraceType, "key11 = {0}", testConfig.key11);
    Trace.WriteInfo(TraceType, "key12 = {0}", testConfig.key12);
    Trace.WriteInfo(TraceType, "key21 = {0}", testConfig.key21);
    Trace.WriteInfo(TraceType, "key22 = {0}", testConfig.key22);

    expect(!updateSuccess) << fatal;
    expect(!key12Updated) << fatal;
    expect(testConfig.key12 == L"value12new") << fatal;

    expect(!key21Updated) << fatal;
    expect(testConfig.key21 == L"value21") << fatal;

    Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
}

static void SmokeConfig()
{
    Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

    // The test expects the file Common.Test.exe.config to exist
    Config config;

    // Check that config has the correct sections
    StringCollection sections;
    config.GetSections(sections);
#if defined(PLATFORM_UNIX)
    expect(8 == sections.size()) << fatal; // Includes the isolated test certificate store.
#else
    expect(7 == sections.size()) << fatal;
#endif

    sections.clear();
    config.GetSections(sections, L"Trace");
    expect(3 == sections.size()) << fatal;

    StringCollection keys;
    config.GetKeys(sections[0], keys);
    expect(2 == keys.size()) << fatal;

    int level;
    expect(config.ReadUnencryptedConfig<int>(sections[0], keys[1], level, 666)) << fatal;
    expect(3 == level) << fatal;

    Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
}

static void CheckConfig()
{
    Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

    Config config;
    int level = 0;
    config.ReadUnencryptedConfig<int>(L"SomeSection/SomeItem", L"SomeProperty", level, 0);
    expect(level == 42) << fatal;

    Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
}

static void SmokeConfigRead()
{
    Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

    // The test expects the file Common.Test.exe.config to exist
    Config config;
    TimeSpan messageTimeout;
    wstring tcpDefaultHost;
    int maxHop;

    config.ReadUnencryptedConfig<int>(TransportSection, MaxHopKey, maxHop, 3);
    config.ReadUnencryptedConfig<TimeSpan>(TransportSection, MessageTimeoutKey, messageTimeout, Common::TimeSpan::FromSeconds(22));
    config.ReadUnencryptedConfig<wstring>(TransportSection, TcpTransportDefaultHostKey, tcpDefaultHost, Common::Environment::GetMachineName());

    expect(3 == maxHop) << fatal;
    expect(L"MySpecialHost" == tcpDefaultHost) << fatal;
    expect(TimeSpan::FromSeconds(15.3) == messageTimeout) << fatal;

    Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
}

static const boost::ut::suite<"ConfigTests"> tests = []
{
    using boost::ut::operator""_test;
    "ConfigTests/ParseStringBackedValues"_test = ParseStringBackedValues;
    "ConfigTests/ParseNumericFields"_test = ParseNumericFields;
    "ConfigTests/ParseFabricVersionInstance"_test = ParseFabricVersionInstance;
    "ConfigTests/UpdateTestWithSectionAddingAndRemoving"_test = UpdateTestWithSectionAddingAndRemoving;
    "ConfigTests/BasicUpdatetest"_test = BasicUpdatetest;
    "ConfigTests/SmokeConfig"_test = SmokeConfig;
    "ConfigTests/CheckConfig"_test = CheckConfig;
    "ConfigTests/SmokeConfigRead"_test = SmokeConfigRead;
};
}
