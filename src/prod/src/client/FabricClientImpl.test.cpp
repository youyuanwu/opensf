// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComBaseImports.h"
#include "FabricClientTypes.h"
#include <cstdint>
#include "Common/Directory.h"
#include "Common/File.h"
#include "Common/FileWriter.h"
#include "Common/Path.h"

import std;
import boost.ut;
import opensf.fabricclient;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace ClientTest
{
    using namespace Common;
    using namespace Client;
    using namespace Transport;
    using namespace Federation;
    using namespace ServiceModel;
        
    const StringLiteral FabricClientImplTestSource = "FabricClientImplTest";

    class ComDummyAddressChangeHandler : 
        public IFabricServicePartitionResolutionChangeHandler
        , public Common::ComUnknownBase
    {
        BEGIN_COM_INTERFACE_LIST(ComDummyAddressChangeHandler)
            COM_INTERFACE_ITEM(IID_IUnknown,IFabricServicePartitionResolutionChangeHandler)
            COM_INTERFACE_ITEM(IID_IFabricServicePartitionResolutionChangeHandler,IFabricServicePartitionResolutionChangeHandler)
        END_COM_INTERFACE_LIST()
    public:
        void STDMETHODCALLTYPE OnChange(
            /* [in] */ IFabricServiceManagementClient *,
            /* [in] */ LONGLONG handlerId,
            /* [in] */ IFabricResolvedServicePartitionResult *,
            /* [in] */ HRESULT error)
        {
            Trace.WriteInfo(FabricClientImplTestSource, "OnChange for {0}: error {1}", handlerId, error);
        }
    };

    class FabricClientImplTest
    {
    protected:
        ~FabricClientImplTest() { expect(MethodCleanup()) << fatal; }
        bool MethodCleanup();

    };

            
    namespace FabricClientImplTestSuite
    {
    struct Cases : FabricClientImplTest
    {
        void FabricClientSettingsTest();
        void SettingsSnapshotBounds();
        void FabricImageStoreClientTest();
    };

    void Cases::SettingsSnapshotBounds()
    {
        auto & config = ClientConfig::GetConfig();
        config.ServiceChangePollInterval = TimeSpan::MaxValue;
        config.ConnectionInitializationTimeout = TimeSpan::FromMilliseconds(2500);
        config.HealthOperationTimeout = TimeSpan::FromSeconds(4294967296.0);
        config.HealthReportSendInterval = TimeSpan::FromSeconds(-1);
        config.HealthReportRetrySendInterval = TimeSpan::FromSeconds(UINT32_MAX);

        FabricClientInternalSettings settings(L"snapshot");
        auto snapshot = settings.GetSettings();
        expect(snapshot.ServiceChangePollIntervalInSeconds == UINT32_MAX);
        expect(snapshot.ConnectionInitializationTimeoutInSeconds == 2u);
        expect(snapshot.HealthOperationTimeoutInSeconds == UINT32_MAX);
        expect(snapshot.HealthReportSendIntervalInSeconds == 0u);
        expect(snapshot.HealthReportRetrySendIntervalInSeconds == UINT32_MAX);

        snapshot.SetAuthTokenBufferSize(UINT32_MAX);
        FabricClientInternalSettings restored(L"restored", std::move(snapshot));
        expect(restored.GetSettings().AuthTokenBufferSize == UINT32_MAX);
    }

    void Cases::FabricClientSettingsTest()
    {
        Trace.WriteInfo(FabricClientImplTestSource, "*** FabricClientSettingsTest");
        
        // Set initial config values (for easier validation)
        auto connectionInitializationTimeout = TimeSpan::FromSeconds(5);
        auto serviceChangePollInterval = TimeSpan::FromSeconds(10);
        std::uint32_t partitionLocationCacheLimit = 133u;
        auto healthOperationTimeout = TimeSpan::FromSeconds(40);
        auto healthReportSendInterval = TimeSpan::FromSeconds(50);
        
        std::uint32_t keepAliveIntervalInSeconds = ClientConfig::GetConfig().KeepAliveIntervalInSeconds;

        // There is no config for ConnectionIdleTimeoutInSeconds
        std::uint32_t connectionIdleTimeoutInSeconds = 42;
        
        ClientConfig::GetConfig().ConnectionInitializationTimeout = connectionInitializationTimeout;
        ClientConfig::GetConfig().ServiceChangePollInterval = serviceChangePollInterval;
        ClientConfig::GetConfig().PartitionLocationCacheLimit = partitionLocationCacheLimit;
        ClientConfig::GetConfig().HealthOperationTimeout = healthOperationTimeout;
        ClientConfig::GetConfig().HealthReportSendInterval = healthReportSendInterval;

        std::vector<std::wstring> entreeServiceAddresses;
        entreeServiceAddresses.push_back(L"127.0.0.1:22222");

        std::shared_ptr<FabricClientImpl> client = std::make_shared<FabricClientImpl>(std::move(entreeServiceAddresses));
        
        // Check fabric client settings match config values
        FabricClientInternalSettingsSPtr crtSettings = client->Settings;
        expect(!(crtSettings->IsStale)) << fatal;
        expect(connectionInitializationTimeout == crtSettings->ConnectionInitializationTimeout) << fatal;
        expect(serviceChangePollInterval == crtSettings->ServiceChangePollInterval) << fatal;
        expect(partitionLocationCacheLimit == crtSettings->PartitionLocationCacheLimit) << fatal;
        expect(keepAliveIntervalInSeconds == crtSettings->KeepAliveIntervalInSeconds) << fatal;
        expect(healthOperationTimeout == crtSettings->HealthOperationTimeout) << fatal;
        expect(healthReportSendInterval == crtSettings->HealthReportSendInterval) << fatal;
        expect(0 == crtSettings->ConnectionIdleTimeoutInSeconds) << fatal;

        FabricClientInternalSettingsSPtr initialSettings = std::move(crtSettings);

        // Change the KeepAliveInterval through "IFabricClientSettings" methods
        keepAliveIntervalInSeconds = 66;
        expect(client->SetKeepAlive(keepAliveIntervalInSeconds).IsSuccess()) << fatal;
        crtSettings = client->Settings;
        expect(initialSettings->IsStale) << fatal;
        expect(!(crtSettings->IsStale)) << fatal;
        expect(connectionInitializationTimeout == crtSettings->ConnectionInitializationTimeout) << fatal;
        expect(serviceChangePollInterval == crtSettings->ServiceChangePollInterval) << fatal;
        expect(partitionLocationCacheLimit == crtSettings->PartitionLocationCacheLimit) << fatal;
        expect(keepAliveIntervalInSeconds == crtSettings->KeepAliveIntervalInSeconds) << fatal;
        expect(healthOperationTimeout == crtSettings->HealthOperationTimeout) << fatal;
        expect(healthReportSendInterval == crtSettings->HealthReportSendInterval) << fatal;
        
        // Change settings through new method
        std::uint32_t connectionInitializationTimeoutInSeconds = 22u;
        std::uint32_t serviceChangePollIntervalInSeconds = 123u;
        partitionLocationCacheLimit = 150u;
        keepAliveIntervalInSeconds = 77u;
        std::uint32_t healthOperationTimeoutInSeconds = 44u;
        std::uint32_t healthReportSendIntervalInSeconds = 55u;

        {
            FabricClientSettings newSettings(
                partitionLocationCacheLimit,
                keepAliveIntervalInSeconds,
                serviceChangePollIntervalInSeconds,
                connectionInitializationTimeoutInSeconds,
                healthOperationTimeoutInSeconds,
                healthReportSendIntervalInSeconds,
                connectionIdleTimeoutInSeconds);

            auto error = client->SetSettings(std::move(newSettings));
            expect(error.IsSuccess()) << "client.SetSettings returned success" << fatal;

            initialSettings = std::move(crtSettings);
            crtSettings = client->Settings;
            expect(initialSettings->IsStale) << fatal;
            expect(!(crtSettings->IsStale)) << fatal;
            expect(connectionInitializationTimeoutInSeconds == crtSettings->ConnectionInitializationTimeout.TotalSeconds()) << fatal;
            expect(serviceChangePollIntervalInSeconds == crtSettings->ServiceChangePollInterval.TotalSeconds()) << fatal;
            expect(partitionLocationCacheLimit == crtSettings->PartitionLocationCacheLimit) << fatal;
            expect(keepAliveIntervalInSeconds == crtSettings->KeepAliveIntervalInSeconds) << fatal;
            expect(healthOperationTimeoutInSeconds == crtSettings->HealthOperationTimeout.TotalSeconds()) << fatal;
            expect(healthReportSendIntervalInSeconds == crtSettings->HealthReportSendInterval.TotalSeconds()) << fatal;
            expect(connectionIdleTimeoutInSeconds == crtSettings->ConnectionIdleTimeoutInSeconds) << fatal;
        }
        
        // Open the client
        expect(client->Open().IsSuccess()) << fatal;
        
        // Setting new cache size not allowed
        {
            FabricClientSettings newSettings(
                partitionLocationCacheLimit + 45,
                keepAliveIntervalInSeconds,
                serviceChangePollIntervalInSeconds,
                connectionInitializationTimeoutInSeconds,
                healthOperationTimeoutInSeconds,
                healthReportSendIntervalInSeconds,
                connectionIdleTimeoutInSeconds);

            auto error = client->SetSettings(std::move(newSettings));
            expect(error.IsError(ErrorCodeValue::InvalidState)) << "client.SetSettings returned InvalidArgument: cache size not dynamic" << fatal;
        
            initialSettings = std::move(crtSettings);
            crtSettings = client->Settings;
            expect(!(initialSettings->IsStale)) << fatal;
            expect(!(crtSettings->IsStale)) << fatal;
            expect(connectionInitializationTimeoutInSeconds == crtSettings->ConnectionInitializationTimeout.TotalSeconds()) << fatal;
            expect(serviceChangePollIntervalInSeconds == crtSettings->ServiceChangePollInterval.TotalSeconds()) << fatal;
            expect(partitionLocationCacheLimit == crtSettings->PartitionLocationCacheLimit) << fatal;
            expect(keepAliveIntervalInSeconds == crtSettings->KeepAliveIntervalInSeconds) << fatal;
            expect(healthOperationTimeoutInSeconds == crtSettings->HealthOperationTimeout.TotalSeconds()) << fatal;
            expect(healthReportSendIntervalInSeconds == crtSettings->HealthReportSendInterval.TotalSeconds()) << fatal;
            expect(connectionIdleTimeoutInSeconds == crtSettings->ConnectionIdleTimeoutInSeconds) << fatal;
        }

        // Setting new keep alive interval is not allowed
        {
            FabricClientSettings newSettings(
                partitionLocationCacheLimit,
                keepAliveIntervalInSeconds + 23,
                serviceChangePollIntervalInSeconds,
                connectionInitializationTimeoutInSeconds,
                healthOperationTimeoutInSeconds,
                healthReportSendIntervalInSeconds,
                connectionIdleTimeoutInSeconds);
            auto error = client->SetSettings(std::move(newSettings));
            expect(error.IsError(ErrorCodeValue::InvalidState)) << "client.SetSettings returned InvalidArgument: KeepAlive not dynamic" << fatal;

            initialSettings = std::move(crtSettings);
            crtSettings = client->Settings;
            expect(!(initialSettings->IsStale)) << fatal;
            expect(!(crtSettings->IsStale)) << fatal;
            expect(connectionInitializationTimeoutInSeconds == crtSettings->ConnectionInitializationTimeout.TotalSeconds()) << fatal;
            expect(serviceChangePollIntervalInSeconds == crtSettings->ServiceChangePollInterval.TotalSeconds()) << fatal;
            expect(partitionLocationCacheLimit == crtSettings->PartitionLocationCacheLimit) << fatal;
            expect(keepAliveIntervalInSeconds == crtSettings->KeepAliveIntervalInSeconds) << fatal;
            expect(healthOperationTimeoutInSeconds == crtSettings->HealthOperationTimeout.TotalSeconds()) << fatal;
            expect(healthReportSendIntervalInSeconds == crtSettings->HealthReportSendInterval.TotalSeconds()) << fatal;
            expect(connectionIdleTimeoutInSeconds == crtSettings->ConnectionIdleTimeoutInSeconds) << fatal;
        }
        
        // Setting new connection idle timeout is not allowed
        {
            FabricClientSettings newSettings(
                partitionLocationCacheLimit,
                keepAliveIntervalInSeconds,
                serviceChangePollIntervalInSeconds,
                connectionInitializationTimeoutInSeconds,
                healthOperationTimeoutInSeconds,
                healthReportSendIntervalInSeconds,
                connectionIdleTimeoutInSeconds + 1);
            auto error = client->SetSettings(std::move(newSettings));
            expect(error.IsError(ErrorCodeValue::InvalidState)) << "client.SetSettings returned InvalidArgument: idle timeout not dynamic" << fatal;

            initialSettings = std::move(crtSettings);
            crtSettings = client->Settings;
            expect(!(initialSettings->IsStale)) << fatal;
            expect(!(crtSettings->IsStale)) << fatal;
            expect(connectionInitializationTimeoutInSeconds == crtSettings->ConnectionInitializationTimeout.TotalSeconds()) << fatal;
            expect(serviceChangePollIntervalInSeconds == crtSettings->ServiceChangePollInterval.TotalSeconds()) << fatal;
            expect(partitionLocationCacheLimit == crtSettings->PartitionLocationCacheLimit) << fatal;
            expect(keepAliveIntervalInSeconds == crtSettings->KeepAliveIntervalInSeconds) << fatal;
            expect(healthOperationTimeoutInSeconds == crtSettings->HealthOperationTimeout.TotalSeconds()) << fatal;
            expect(healthReportSendIntervalInSeconds == crtSettings->HealthReportSendInterval.TotalSeconds()) << fatal;
            expect(connectionIdleTimeoutInSeconds == crtSettings->ConnectionIdleTimeoutInSeconds) << fatal;
        }


        // Changing connection initialization timeout is allowed
        {
            connectionInitializationTimeoutInSeconds = 4;
            FabricClientSettings newSettings(
                partitionLocationCacheLimit,
                keepAliveIntervalInSeconds,
                serviceChangePollIntervalInSeconds,
                connectionInitializationTimeoutInSeconds,
                healthOperationTimeoutInSeconds,
                healthReportSendIntervalInSeconds,
                connectionIdleTimeoutInSeconds);
            auto error = client->SetSettings(std::move(newSettings));
            expect(error.IsSuccess()) << "client.SetSettings returned success" << fatal;

            initialSettings = std::move(crtSettings);
            crtSettings = client->Settings;
            expect(initialSettings->IsStale) << fatal;
            expect(!(crtSettings->IsStale)) << fatal;

            expect(connectionInitializationTimeoutInSeconds == crtSettings->ConnectionInitializationTimeout.TotalSeconds()) << fatal;
            expect(serviceChangePollIntervalInSeconds == crtSettings->ServiceChangePollInterval.TotalSeconds()) << fatal;
            expect(partitionLocationCacheLimit == crtSettings->PartitionLocationCacheLimit) << fatal;
            expect(keepAliveIntervalInSeconds == crtSettings->KeepAliveIntervalInSeconds) << fatal;
            expect(healthOperationTimeoutInSeconds == crtSettings->HealthOperationTimeout.TotalSeconds()) << fatal;
            expect(healthReportSendIntervalInSeconds == crtSettings->HealthReportSendInterval.TotalSeconds()) << fatal;
            expect(connectionIdleTimeoutInSeconds == crtSettings->ConnectionIdleTimeoutInSeconds) << fatal;
        }

        // Changing health operation timeout and send report interval is allowed
        {
            healthOperationTimeoutInSeconds = 80;
            healthReportSendIntervalInSeconds = 90;
            FabricClientSettings newSettings(
                partitionLocationCacheLimit,
                keepAliveIntervalInSeconds,
                serviceChangePollIntervalInSeconds,
                connectionInitializationTimeoutInSeconds,
                healthOperationTimeoutInSeconds,
                healthReportSendIntervalInSeconds,
                connectionIdleTimeoutInSeconds);
            auto error = client->SetSettings(std::move(newSettings));
            expect(error.IsSuccess()) << "client.SetSettings returned success" << fatal;

            initialSettings = std::move(crtSettings);
            crtSettings = client->Settings;
            expect(initialSettings->IsStale) << fatal;
            expect(!(crtSettings->IsStale)) << fatal;

            expect(connectionInitializationTimeoutInSeconds == crtSettings->ConnectionInitializationTimeout.TotalSeconds()) << fatal;
            expect(serviceChangePollIntervalInSeconds == crtSettings->ServiceChangePollInterval.TotalSeconds()) << fatal;
            expect(partitionLocationCacheLimit == crtSettings->PartitionLocationCacheLimit) << fatal;
            expect(keepAliveIntervalInSeconds == crtSettings->KeepAliveIntervalInSeconds) << fatal;
            expect(healthOperationTimeoutInSeconds == crtSettings->HealthOperationTimeout.TotalSeconds()) << fatal;
            expect(healthReportSendIntervalInSeconds == crtSettings->HealthReportSendInterval.TotalSeconds()) << fatal;
            expect(connectionIdleTimeoutInSeconds == crtSettings->ConnectionIdleTimeoutInSeconds) << fatal;
        }
        
        expect(client->Close().IsSuccess()) << fatal;
    }

    void Cases::FabricImageStoreClientTest()
    {
        Trace.WriteInfo(FabricClientImplTestSource, "*** FabricImageStoreClientTest");

        std::wstring imageStoreDirectory = Path::Combine(Directory::GetCurrentDirectoryW(), Guid::NewGuid().ToString());
        std::wstring imageStoreConnectionString = wformatString("file:{0}", imageStoreDirectory);

        auto error = Directory::Create2(imageStoreDirectory);
        expect(error.IsSuccess()) << "Create ImageStore directory" << fatal;

        std::vector<std::wstring> entreeServiceAddresses;
        entreeServiceAddresses.push_back(L"127.0.0.1:22222");

        std::shared_ptr<FabricClientImpl> client = std::make_shared<FabricClientImpl>(std::move(entreeServiceAddresses));

        std::wstring sourceFullPath = Path::Combine(Directory::GetCurrentDirectoryW(), Guid::NewGuid().ToString());
        FileWriter writer;
        writer.TryOpen(sourceFullPath);
        writer.WriteString("TestFile");
        writer.Close();

        std::wstring destinationRelativePath = Guid::NewGuid().ToString();
        error = client->Upload(
            imageStoreConnectionString,
            sourceFullPath,
            destinationRelativePath,
            true);
        expect(error.IsSuccess()) << "ImageStoreClient Upload." << fatal;
        expect(File::Exists(Path::Combine(imageStoreDirectory, destinationRelativePath))) << "File Exists after upload" << fatal;

        error = client->Delete(
            imageStoreConnectionString,
            destinationRelativePath);
        expect(error.IsSuccess()) << "ImageStoreClient Delete" << fatal;
        expect(!File::Exists(Path::Combine(imageStoreDirectory, destinationRelativePath))) << "File Exists after delete" << fatal;

        File::Delete2(sourceFullPath);
        Directory::Delete(imageStoreDirectory, true, true);
    }

    static const boost::ut::suite<"FabricClientImplTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "FabricClientImplTestSuite/FabricClientSettingsTest"_test = [] { Cases().FabricClientSettingsTest(); };
        "FabricClientImplTestSuite/SettingsSnapshotBounds"_test = [] { Cases().SettingsSnapshotBounds(); };
        "FabricClientImplTestSuite/FabricImageStoreClientTest"_test = [] { Cases().FabricImageStoreClientTest(); };
    };
    }

    bool FabricClientImplTest::MethodCleanup()
    {
        ClientConfig::GetConfig().Test_Reset();

        return true;
    }

}
