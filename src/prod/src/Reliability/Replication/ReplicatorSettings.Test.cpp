// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "TestReplicatorTypes.h"
#include <cstdint>
#include "Common/ConfigSettingsConfigStore.h"
#include "Common/TestPortHelper.h"

#include "Common/Config.h"
 #include "ComTestStatefulServicePartition.h"
#include "ComTestStateProvider.h"
#include "ComProxyTestReplicator.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace ReplicationUnitTest
{
    using namespace Common;
    using namespace Reliability::ReplicationComponent;
    

    static StringLiteral const PublicTestSource("TESTReplicatorSettings");

    class TestReplicatorSettings
    {
    protected:
        TestReplicatorSettings() { expect(Setup()) << fatal; }
        bool Setup();

        class DummyRoot : public ComponentRoot
        {
        public:
            ~DummyRoot() {}
        };

        static ComponentRoot const & GetRoot();

        static std::wstring NextAddress()
        {
            std::uint16_t port = 0;
            TestPortHelper::GetPorts(1, port);
            return wformatString("127.0.0.1:{0}", port);
        }

        static void CreateReplicator(
            ComReplicatorFactory & factory,
            /* [in][optional] */ FABRIC_REPLICATOR_SETTINGS *settings,
            /* [out] */ ComPointer<IFabricStateReplicator> & replicator)
        {
            return CreateReplicator(factory, settings, S_OK, replicator);
        }

        static void CreateReplicator(
            ComReplicatorFactory & factory,
            /* [in][optional] */ FABRIC_REPLICATOR_SETTINGS *settings,
            HRESULT expectedHr,
            /* [out] */ ComPointer<IFabricStateReplicator> & replicator)
        {
            expect(factory.Open(L"0").IsSuccess()) << "ComReplicatorFactory opened" << fatal;
            Guid partitionId = Guid::NewGuid();
            IReplicatorHealthClientSPtr temp;
            ComTestStatefulServicePartition * partition = new ComTestStatefulServicePartition(partitionId);
            auto hr = factory.CreateReplicator(
                0LL,
                partition,
                new ComTestStateProvider(0, -1, TestReplicatorSettings::GetRoot()),
                settings,
                true,
                std::move(temp),
                replicator.InitializationAddress());

            expect(expectedHr == hr) << "Create replicator" << fatal;

            if (FAILED(hr))
            {
                return;
            }

            IFabricReplicator *replicatorObj;
            expect(SUCCEEDED(replicator->QueryInterface(
                IID_IFabricReplicator,
                reinterpret_cast<void**>(&replicatorObj)))) << "Query for IFabricReplicator" << fatal;

            IFabricStateReplicator *replicatorStateObj;
            expect(SUCCEEDED(replicator->QueryInterface(
                IID_IFabricStateReplicator2,
                reinterpret_cast<void**>(&replicatorStateObj)))) << "Query for IFabricStateReplicator2" << fatal;
        }

        void ResetSettingsStructures()
        {
            reSettings_.Flags = 0;
            reSettings_.Reserved = &reSettingsEx1_;
            reSettingsEx1_.Reserved = &reSettingsEx2_;
            reSettingsEx2_.Reserved = &reSettingsEx3_;
            reSettingsEx3_.Reserved = &reSettingsEx4_;
            reSettingsEx4_.Reserved = nullptr;
        }

        void UpdateConfig(std::wstring name, std::wstring newvalue, ConfigSettings & settings, std::shared_ptr<ConfigSettingsConfigStore> & store)
        {
            ConfigSection section;
            section.Name = L"Replication";

            ConfigParameter d1;
            d1.Name = name;
            d1.Value = newvalue;

            section.Parameters[d1.Name] = d1;
            settings.Sections[section.Name] = section;

            store->Update(settings);
        }

        void VerifySettingsForFlags(DWORD flags, FABRIC_REPLICATOR_SETTINGS const * actual, FABRIC_REPLICATOR_SETTINGS const * expected)
        {
            FABRIC_REPLICATOR_SETTINGS_EX1 const * actualEx1 = (FABRIC_REPLICATOR_SETTINGS_EX1*)actual->Reserved;
            FABRIC_REPLICATOR_SETTINGS_EX2 const * actualEx2 = (FABRIC_REPLICATOR_SETTINGS_EX2*)actualEx1->Reserved;
            FABRIC_REPLICATOR_SETTINGS_EX3 const * actualEx3 = (FABRIC_REPLICATOR_SETTINGS_EX3*)actualEx2->Reserved;
            FABRIC_REPLICATOR_SETTINGS_EX4 const * actualEx4 = (FABRIC_REPLICATOR_SETTINGS_EX4*)actualEx3->Reserved;

            FABRIC_REPLICATOR_SETTINGS_EX1 const * expectedEx1 = (FABRIC_REPLICATOR_SETTINGS_EX1*)expected->Reserved;
            FABRIC_REPLICATOR_SETTINGS_EX2 const * expectedEx2 = (FABRIC_REPLICATOR_SETTINGS_EX2*)expectedEx1->Reserved;
            FABRIC_REPLICATOR_SETTINGS_EX3 const * expectedEx3 = (FABRIC_REPLICATOR_SETTINGS_EX3*)expectedEx2->Reserved;
            FABRIC_REPLICATOR_SETTINGS_EX4 const * expectedEx4 = (FABRIC_REPLICATOR_SETTINGS_EX4*)expectedEx3->Reserved;

            // Do not compare flags values intentionally in the 2 structures
            if ((flags & FABRIC_REPLICATOR_ADDRESS) != 0)
            {
                std::wstring actualStr(actual->ReplicatorAddress);
                std::wstring expectedStr(expected->ReplicatorAddress);
                expect(expectedStr == actualStr) << "ReplicatorAddress" << fatal;
                // The address is specified
            }

            if ((flags & FABRIC_REPLICATOR_RETRY_INTERVAL) != 0)
            {
                expect(expected->RetryIntervalMilliseconds == actual->RetryIntervalMilliseconds) << "RetryIntervalMilliseconds" << fatal;
            }

            if ((flags & FABRIC_REPLICATOR_BATCH_ACKNOWLEDGEMENT_INTERVAL) != 0)
            {
                expect(expected->BatchAcknowledgementIntervalMilliseconds == actual->BatchAcknowledgementIntervalMilliseconds) << "BatchAcknowledgementIntervalMilliseconds" << fatal;
            }

            if ((flags & FABRIC_REPLICATOR_REQUIRE_SERVICE_ACK) != 0)
            {
                expect(expected->RequireServiceAck == actual->RequireServiceAck) << "RequireServiceAck" << fatal;
            }

            if ((flags & FABRIC_REPLICATOR_REPLICATION_QUEUE_INITIAL_SIZE) != 0)
            {
                expect(expected->InitialReplicationQueueSize == actual->InitialReplicationQueueSize) << "InitialReplicationQueueSize" << fatal;

                bool checkPrimary = true;
                bool checkSecondary = true;

                if ((flags & FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_INITIAL_SIZE) != 0)
                {
                    checkPrimary = false; // since this flag overrides the value
                }

                if ((flags & FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_INITIAL_SIZE) != 0)
                {
                    checkSecondary = false; // since this flag overrides the value
                }

                if (checkPrimary)
                    expect(expected->InitialReplicationQueueSize == actualEx3->InitialPrimaryReplicationQueueSize) << "InitialReplicationQueueSize" << fatal;
                if (checkSecondary)
                    expect(expected->InitialReplicationQueueSize == actualEx3->InitialSecondaryReplicationQueueSize) << "InitialReplicationQueueSize" << fatal;
            }
            if ((flags & FABRIC_REPLICATOR_REPLICATION_QUEUE_MAX_SIZE) != 0)
            {
                expect(expected->MaxReplicationQueueSize == actual->MaxReplicationQueueSize) << "MaxReplicationQueueSize" << fatal;

                bool checkPrimary = true;
                bool checkSecondary = true;

                if ((flags & FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_MAX_SIZE) != 0)
                {
                    checkPrimary = false; // since this flag overrides the value
                }

                if ((flags & FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_MAX_SIZE) != 0)
                {
                    checkSecondary = false; // since this flag overrides the value
                }

                if (checkPrimary)
                    expect(expected->MaxReplicationQueueSize == actualEx3->MaxPrimaryReplicationQueueSize) << "MaxReplicationQueueSize" << fatal;
                if (checkSecondary)
                    expect(expected->MaxReplicationQueueSize == actualEx3->MaxSecondaryReplicationQueueSize) << "MaxReplicationQueueSize" << fatal;
            }
            if ((flags & FABRIC_REPLICATOR_REPLICATION_QUEUE_MAX_MEMORY_SIZE) != 0)
            {
                expect(expectedEx1->MaxReplicationQueueMemorySize == actualEx1->MaxReplicationQueueMemorySize) << "MaxReplicationQueueMemorySize" << fatal;

                bool checkPrimary = true;
                bool checkSecondary = true;

                if ((flags & FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_MAX_MEMORY_SIZE) != 0)
                {
                    checkPrimary = false; // since this flag overrides the value
                }

                if ((flags & FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_MAX_MEMORY_SIZE) != 0)
                {
                    checkSecondary = false; // since this flag overrides the value
                }

                if (checkPrimary)
                    expect(expectedEx1->MaxReplicationQueueMemorySize == actualEx3->MaxPrimaryReplicationQueueMemorySize) << "MaxReplicationQueueMemorySize" << fatal;
                if (checkSecondary)
                    expect(expectedEx1->MaxReplicationQueueMemorySize == actualEx3->MaxSecondaryReplicationQueueMemorySize) << "MaxReplicationQueueMemorySize" << fatal;
            }
            if ((flags & FABRIC_REPLICATOR_COPY_QUEUE_INITIAL_SIZE) != 0)
            {
                expect(expected->InitialCopyQueueSize == actual->InitialCopyQueueSize) << "InitialCopyQueueSize" << fatal;
            }
            if ((flags & FABRIC_REPLICATOR_COPY_QUEUE_MAX_SIZE) != 0)
            {
                expect(expected->MaxCopyQueueSize == actual->MaxCopyQueueSize) << "MaxCopyQueueSize" << fatal;
            }
            if ((flags & FABRIC_REPLICATOR_SECONDARY_CLEAR_ACKNOWLEDGED_OPERATIONS) != 0)
            {
                expect(expectedEx1->SecondaryClearAcknowledgedOperations == actualEx1->SecondaryClearAcknowledgedOperations) << "SecondaryClearAcknowledgedOperations" << fatal;
            }
            if ((flags & FABRIC_REPLICATOR_REPLICATION_MESSAGE_MAX_SIZE) != 0)
            {
                expect(expectedEx1->MaxReplicationMessageSize == actualEx1->MaxReplicationMessageSize) << "MaxReplicationMessageSize" << fatal;
            }
            if ((flags & FABRIC_REPLICATOR_USE_STREAMFAULTS_AND_ENDOFSTREAM_OPERATIONACK) != 0)
            {
                expect(expectedEx2->UseStreamFaultsAndEndOfStreamOperationAck == actualEx2->UseStreamFaultsAndEndOfStreamOperationAck) << "UseStreamFaultsAndEndOfStreamOperationAck" << fatal;
            }
            if ((flags & FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_INITIAL_SIZE) != 0 ||
                (flags & FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_MAX_SIZE) != 0 ||
                (flags & FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_MAX_MEMORY_SIZE) != 0 ||
                (flags & FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_INITIAL_SIZE) != 0 ||
                (flags & FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_MAX_SIZE) != 0 ||
                (flags & FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_MAX_MEMORY_SIZE) != 0)
            {
                if ((flags & FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_INITIAL_SIZE) != 0)
                {
                    expect(expectedEx3->InitialSecondaryReplicationQueueSize == actualEx3->InitialSecondaryReplicationQueueSize) << "InitialSecondaryReplicationQueueSize" << fatal;
                }
                if ((flags & FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_INITIAL_SIZE) != 0)
                {
                    expect(expectedEx3->InitialPrimaryReplicationQueueSize == actualEx3->InitialPrimaryReplicationQueueSize) << "InitialPrimaryReplicationQueueSize" << fatal;
                }
                if ((flags & FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_MAX_SIZE) != 0)
                {
                    expect(expectedEx3->MaxSecondaryReplicationQueueSize == actualEx3->MaxSecondaryReplicationQueueSize) << "MaxSecondaryReplicationQueueSize" << fatal;
                }
                if ((flags & FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_MAX_MEMORY_SIZE) != 0)
                {
                    expect(expectedEx3->MaxSecondaryReplicationQueueMemorySize == actualEx3->MaxSecondaryReplicationQueueMemorySize) << "MaxSecondaryReplicationQueueMemorySize" << fatal;
                }
                if ((flags & FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_MAX_SIZE) != 0)
                {
                    expect(expectedEx3->MaxPrimaryReplicationQueueSize == actualEx3->MaxPrimaryReplicationQueueSize) << "MaxPrimaryReplicationQueueSize" << fatal;
                }
                if ((flags & FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_MAX_MEMORY_SIZE) != 0)
                {
                    expect(expectedEx3->MaxPrimaryReplicationQueueMemorySize == actualEx3->MaxPrimaryReplicationQueueMemorySize) << "MaxPrimaryReplicationQueueMemorySize" << fatal;
                }
            }
            if ((flags & FABRIC_REPLICATOR_PRIMARY_WAIT_FOR_PENDING_QUORUMS_TIMEOUT) != 0)
            {
                expect(expectedEx3->PrimaryWaitForPendingQuorumsTimeoutMilliseconds == actualEx3->PrimaryWaitForPendingQuorumsTimeoutMilliseconds) << "PrimaryWaitForPendingQuorumsTimeoutMilliseconds" << fatal;
            }
            if ((flags & FABRIC_REPLICATOR_LISTEN_ADDRESS) != 0 ||
                (flags & FABRIC_REPLICATOR_PUBLISH_ADDRESS) != 0)
            {
                if ((flags & FABRIC_REPLICATOR_LISTEN_ADDRESS) != 0)
                {
                    std::wstring actualStr(actualEx4->ReplicatorListenAddress);
                    std::wstring expectedStr(expectedEx4->ReplicatorListenAddress);
                    expect(expectedStr == actualStr) << "ReplicatorListenAddress" << fatal;
                }
                if ((flags & FABRIC_REPLICATOR_PUBLISH_ADDRESS) != 0)
                {
                    std::wstring actualStr(actualEx4->ReplicatorPublishAddress);
                    std::wstring expectedStr(expectedEx4->ReplicatorPublishAddress);
                    expect(expectedStr == actualStr) << "ReplicatorPublishAddress" << fatal;
                }
            }
        }

        FABRIC_REPLICATOR_SETTINGS reSettings_;
        FABRIC_REPLICATOR_SETTINGS_EX1 reSettingsEx1_;
        FABRIC_REPLICATOR_SETTINGS_EX2 reSettingsEx2_;
        FABRIC_REPLICATOR_SETTINGS_EX3 reSettingsEx3_;
        FABRIC_REPLICATOR_SETTINGS_EX4 reSettingsEx4_;
    };
    


    namespace TestReplicatorSettingsSuite
    {
    struct Cases : TestReplicatorSettings
    {
        void TestOldQueueConfigsUsage();
        void TestNewPrimaryQueueConfigsUsage();
        void TestNewSecondaryQueueConfigsUsage();
        void TestNewPrimaryAndSecondaryQueueConfigsUsage();
        void TestPrimaryQueueConfigsUsageWithConflicts();
        void TestSecondaryQueueConfigsUsageWithConflicts();
        void TestReplicatorListenAndPublishAddressIsDefaultedToOldReplicatorAddress();
        void TestReplicatorListenAndPublishAddress();
        void TestNewPrimaryAndSecondaryQueueConfigsUsageWithConflicts();
        void TestDynamicUpdates();
    };

    void Cases::TestOldQueueConfigsUsage()
    {
        ComReplicatorFactory factory(TestReplicatorSettings::GetRoot());
        ComPointer<IFabricStateReplicator> replicator;
        ResetSettingsStructures();

        DWORD initialQueueSize = 4096;
        DWORD maxQueueSize = 8192;
        DWORD maxQueueMemorySize = 123*1024*1024;

        reSettings_.Flags |= FABRIC_REPLICATOR_REPLICATION_QUEUE_INITIAL_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_REPLICATION_QUEUE_MAX_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_REPLICATION_QUEUE_MAX_MEMORY_SIZE;

        reSettings_.InitialReplicationQueueSize = initialQueueSize;
        reSettings_.MaxReplicationQueueSize = maxQueueSize;
        reSettingsEx1_.MaxReplicationQueueMemorySize = maxQueueMemorySize;

        TestReplicatorSettings::CreateReplicator(factory, &reSettings_, replicator);

        ComPointer<IFabricStateReplicator2> replicator2;
        ComPointer<IFabricReplicatorSettingsResult> settingsResult;

        replicator->QueryInterface(IID_IFabricStateReplicator2, reinterpret_cast<void**>(&replicator2));
        replicator2->GetReplicatorSettings(settingsResult.InitializationAddress());

        FABRIC_REPLICATOR_SETTINGS const * outputResult = settingsResult->get_ReplicatorSettings();
        VerifySettingsForFlags(reSettings_.Flags, outputResult, &reSettings_);
        factory.Close();
    }

    void Cases::TestNewPrimaryQueueConfigsUsage()
    {
        ComReplicatorFactory factory(TestReplicatorSettings::GetRoot());
        ComPointer<IFabricStateReplicator> replicator;
        ResetSettingsStructures();

        DWORD initialQueueSize = 512;
        DWORD maxQueueSize = 2048;
        DWORD maxQueueMemorySize = 126*1024*1024;

        reSettings_.Flags |= FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_INITIAL_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_MAX_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_MAX_MEMORY_SIZE;

        reSettingsEx3_.InitialPrimaryReplicationQueueSize = initialQueueSize;
        reSettingsEx3_.MaxPrimaryReplicationQueueSize = maxQueueSize;
        reSettingsEx3_.MaxPrimaryReplicationQueueMemorySize = maxQueueMemorySize;

        TestReplicatorSettings::CreateReplicator(factory, &reSettings_, replicator);

        ComPointer<IFabricStateReplicator2> replicator2;
        ComPointer<IFabricReplicatorSettingsResult> settingsResult;

        replicator->QueryInterface(IID_IFabricStateReplicator2, reinterpret_cast<void**>(&replicator2));
        replicator2->GetReplicatorSettings(settingsResult.InitializationAddress());

        FABRIC_REPLICATOR_SETTINGS const * outputResult = settingsResult->get_ReplicatorSettings();
        VerifySettingsForFlags(reSettings_.Flags, outputResult, &reSettings_);
        factory.Close();
    }

    void Cases::TestNewSecondaryQueueConfigsUsage()
    {
        ComReplicatorFactory factory(TestReplicatorSettings::GetRoot());
        ComPointer<IFabricStateReplicator> replicator;
        ResetSettingsStructures();

        DWORD initialQueueSize = 32;
        DWORD maxQueueSize = 64;
        DWORD maxQueueMemorySize = 626*1024*1024;

        reSettings_.Flags |= FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_INITIAL_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_MAX_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_MAX_MEMORY_SIZE;

        reSettingsEx3_.InitialSecondaryReplicationQueueSize = initialQueueSize;
        reSettingsEx3_.MaxSecondaryReplicationQueueSize = maxQueueSize;
        reSettingsEx3_.MaxSecondaryReplicationQueueMemorySize = maxQueueMemorySize;

        TestReplicatorSettings::CreateReplicator(factory, &reSettings_, replicator);

        ComPointer<IFabricStateReplicator2> replicator2;
        ComPointer<IFabricReplicatorSettingsResult> settingsResult;

        replicator->QueryInterface(IID_IFabricStateReplicator2, reinterpret_cast<void**>(&replicator2));
        replicator2->GetReplicatorSettings(settingsResult.InitializationAddress());

        FABRIC_REPLICATOR_SETTINGS const * outputResult = settingsResult->get_ReplicatorSettings();
        VerifySettingsForFlags(reSettings_.Flags, outputResult, &reSettings_);
        factory.Close();
    }

    void Cases::TestNewPrimaryAndSecondaryQueueConfigsUsage()
    {
        ComReplicatorFactory factory(TestReplicatorSettings::GetRoot());
        ComPointer<IFabricStateReplicator> replicator;
        ResetSettingsStructures();

        DWORD initialQueueSize = 8;
        DWORD maxQueueSize = 32;
        DWORD maxQueueMemorySize = 63*1024*1024;

        reSettings_.Flags |= FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_INITIAL_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_MAX_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_MAX_MEMORY_SIZE;

        reSettings_.Flags |= FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_INITIAL_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_MAX_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_MAX_MEMORY_SIZE;

        reSettingsEx3_.InitialSecondaryReplicationQueueSize = initialQueueSize*2;
        reSettingsEx3_.MaxSecondaryReplicationQueueSize = maxQueueSize*2;
        reSettingsEx3_.MaxSecondaryReplicationQueueMemorySize = maxQueueMemorySize*2;

        reSettingsEx3_.InitialPrimaryReplicationQueueSize = initialQueueSize;
        reSettingsEx3_.MaxPrimaryReplicationQueueSize = maxQueueSize;
        reSettingsEx3_.MaxPrimaryReplicationQueueMemorySize = maxQueueMemorySize;

        TestReplicatorSettings::CreateReplicator(factory, &reSettings_, replicator);

        ComPointer<IFabricStateReplicator2> replicator2;
        ComPointer<IFabricReplicatorSettingsResult> settingsResult;

        replicator->QueryInterface(IID_IFabricStateReplicator2, reinterpret_cast<void**>(&replicator2));
        replicator2->GetReplicatorSettings(settingsResult.InitializationAddress());

        FABRIC_REPLICATOR_SETTINGS const * outputResult = settingsResult->get_ReplicatorSettings();
        VerifySettingsForFlags(reSettings_.Flags, outputResult, &reSettings_);
        factory.Close();
    }

    void Cases::TestPrimaryQueueConfigsUsageWithConflicts()
    {
        ComReplicatorFactory factory(TestReplicatorSettings::GetRoot());
        ComPointer<IFabricStateReplicator> replicator;
        ResetSettingsStructures();

        DWORD initialQueueSize = 8;
        DWORD maxQueueSize = 32;
        DWORD maxQueueMemorySize = 63*1024*1024;

        reSettings_.Flags |= FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_INITIAL_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_MAX_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_MAX_MEMORY_SIZE;

        reSettings_.Flags |= FABRIC_REPLICATOR_REPLICATION_QUEUE_INITIAL_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_REPLICATION_QUEUE_MAX_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_REPLICATION_QUEUE_MAX_MEMORY_SIZE;

        reSettingsEx3_.InitialPrimaryReplicationQueueSize = initialQueueSize;
        reSettingsEx3_.MaxPrimaryReplicationQueueSize = maxQueueSize;
        reSettingsEx3_.MaxPrimaryReplicationQueueMemorySize = maxQueueMemorySize;

        reSettings_.InitialReplicationQueueSize = 128;
        reSettings_.MaxReplicationQueueSize = 256;
        reSettingsEx1_.MaxReplicationQueueMemorySize = maxQueueMemorySize*2;

        TestReplicatorSettings::CreateReplicator(factory, &reSettings_, replicator);

        ComPointer<IFabricStateReplicator2> replicator2;
        ComPointer<IFabricReplicatorSettingsResult> settingsResult;

        replicator->QueryInterface(IID_IFabricStateReplicator2, reinterpret_cast<void**>(&replicator2));
        replicator2->GetReplicatorSettings(settingsResult.InitializationAddress());

        FABRIC_REPLICATOR_SETTINGS const * outputResult = settingsResult->get_ReplicatorSettings();
        VerifySettingsForFlags(reSettings_.Flags, outputResult, &reSettings_);
        factory.Close();
    }

    void Cases::TestSecondaryQueueConfigsUsageWithConflicts()
    {
        ComReplicatorFactory factory(TestReplicatorSettings::GetRoot());
        ComPointer<IFabricStateReplicator> replicator;
        ResetSettingsStructures();

        DWORD initialQueueSize = 32;
        DWORD maxQueueSize = 64;
        DWORD maxQueueMemorySize = 626*1024*1024;

        reSettings_.Flags |= FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_INITIAL_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_MAX_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_MAX_MEMORY_SIZE;

        reSettings_.Flags |= FABRIC_REPLICATOR_REPLICATION_QUEUE_INITIAL_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_REPLICATION_QUEUE_MAX_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_REPLICATION_QUEUE_MAX_MEMORY_SIZE;

        reSettingsEx3_.InitialSecondaryReplicationQueueSize = initialQueueSize;
        reSettingsEx3_.MaxSecondaryReplicationQueueSize = maxQueueSize;
        reSettingsEx3_.MaxSecondaryReplicationQueueMemorySize = maxQueueMemorySize;

        reSettings_.InitialReplicationQueueSize = 128;
        reSettings_.MaxReplicationQueueSize = 256;
        reSettingsEx1_.MaxReplicationQueueMemorySize = maxQueueMemorySize*2;

        TestReplicatorSettings::CreateReplicator(factory, &reSettings_, replicator);

        ComPointer<IFabricStateReplicator2> replicator2;
        ComPointer<IFabricReplicatorSettingsResult> settingsResult;

        replicator->QueryInterface(IID_IFabricStateReplicator2, reinterpret_cast<void**>(&replicator2));
        replicator2->GetReplicatorSettings(settingsResult.InitializationAddress());

        FABRIC_REPLICATOR_SETTINGS const * outputResult = settingsResult->get_ReplicatorSettings();
        VerifySettingsForFlags(reSettings_.Flags, outputResult, &reSettings_);
        factory.Close();
    }

    void Cases::TestReplicatorListenAndPublishAddressIsDefaultedToOldReplicatorAddress()
    {
        ComReplicatorFactory factory(TestReplicatorSettings::GetRoot());
        ComPointer<IFabricStateReplicator> replicator;
        ResetSettingsStructures();

        reSettings_.Flags |= FABRIC_REPLICATOR_ADDRESS;
        auto const address = NextAddress();
        reSettings_.ReplicatorAddress = address.c_str();

        TestReplicatorSettings::CreateReplicator(factory, &reSettings_, replicator);

        // Set this after calling create replicator
        reSettings_.Flags |= FABRIC_REPLICATOR_LISTEN_ADDRESS;
        reSettings_.Flags |= FABRIC_REPLICATOR_PUBLISH_ADDRESS;
        reSettingsEx4_.ReplicatorPublishAddress = address.c_str();
        reSettingsEx4_.ReplicatorListenAddress = address.c_str();

        ComPointer<IFabricStateReplicator2> replicator2;
        ComPointer<IFabricReplicatorSettingsResult> settingsResult;

        replicator->QueryInterface(IID_IFabricStateReplicator2, reinterpret_cast<void**>(&replicator2));
        replicator2->GetReplicatorSettings(settingsResult.InitializationAddress());

        FABRIC_REPLICATOR_SETTINGS const * outputResult = settingsResult->get_ReplicatorSettings();
        VerifySettingsForFlags(reSettings_.Flags, outputResult, &reSettings_);
        factory.Close();
    }

    void Cases::TestReplicatorListenAndPublishAddress()
    {
        ComReplicatorFactory factory(TestReplicatorSettings::GetRoot());
        ComPointer<IFabricStateReplicator> replicator;
        ResetSettingsStructures();

        reSettings_.Flags |= FABRIC_REPLICATOR_LISTEN_ADDRESS;
        reSettings_.Flags |= FABRIC_REPLICATOR_PUBLISH_ADDRESS;
        reSettings_.Flags |= FABRIC_REPLICATOR_ADDRESS;
        auto const address = NextAddress();
        auto const publishAddress = NextAddress();
        auto const listenAddress = NextAddress();
        reSettings_.ReplicatorAddress = address.c_str();
        reSettingsEx4_.ReplicatorPublishAddress = publishAddress.c_str();
        reSettingsEx4_.ReplicatorListenAddress = listenAddress.c_str();

        TestReplicatorSettings::CreateReplicator(factory, &reSettings_, replicator);

        ComPointer<IFabricStateReplicator2> replicator2;
        ComPointer<IFabricReplicatorSettingsResult> settingsResult;

        replicator->QueryInterface(IID_IFabricStateReplicator2, reinterpret_cast<void**>(&replicator2));
        replicator2->GetReplicatorSettings(settingsResult.InitializationAddress());

        FABRIC_REPLICATOR_SETTINGS const * outputResult = settingsResult->get_ReplicatorSettings();
        VerifySettingsForFlags(reSettings_.Flags, outputResult, &reSettings_);
        factory.Close();
    }

// Cannot enable this test as there is no way to set the replicator address cleanly as part of REConfig
/*
    BOOST_AUTO_TEST_CASE(TestReplicatorListenAndPublishAddressWhenRESettingsIsNull)
    {
        //
        // WORK AROUND ALERT - Config subsystem replaces "0" in ReplicatorAddress if provided in cluster manifest to "IP:Port".
        // The Listen and Publish Address must be initialized to this to ensure customers using "0" are not broken if the default values are specified for the listen and publish addresses
        // 
        // Disable this workaround once the config subsystem logic moves into deployer
        //
        // RD: RDBug 10589649: Config subsystem loads ipaddress:port if config name ends with "Address" - Move this logic into deployer
        //

        wstring replicatorAddress = L"localhost:10123"; // This is set in the Replication.Test.exe.cfg

        ComReplicatorFactory factory(TestReplicatorSettings::GetRoot());
        ComPointer<IFabricStateReplicator> replicator;
        ResetSettingsStructures();

        TestReplicatorSettings::CreateReplicator(factory, nullptr, replicator);

        ComPointer<IFabricStateReplicator2> replicator2;
        ComPointer<IFabricReplicatorSettingsResult> settingsResult;

        replicator->QueryInterface(IID_IFabricStateReplicator2, reinterpret_cast<void**>(&replicator2));
        replicator2->GetReplicatorSettings(settingsResult.InitializationAddress());

        FABRIC_REPLICATOR_SETTINGS const * actual = settingsResult->get_ReplicatorSettings();
        FABRIC_REPLICATOR_SETTINGS_EX1 const * actualEx1 = (FABRIC_REPLICATOR_SETTINGS_EX1*)actual->Reserved;
        FABRIC_REPLICATOR_SETTINGS_EX2 const * actualEx2 = (FABRIC_REPLICATOR_SETTINGS_EX2*)actualEx1->Reserved;
        FABRIC_REPLICATOR_SETTINGS_EX3 const * actualEx3 = (FABRIC_REPLICATOR_SETTINGS_EX3*)actualEx2->Reserved;
        FABRIC_REPLICATOR_SETTINGS_EX4 const * actualEx4 = (FABRIC_REPLICATOR_SETTINGS_EX4*)actualEx3->Reserved;

        wstring actualListenAddress(actualEx4->ReplicatorListenAddress);
        wstring actualPublishAddress(actualEx4->ReplicatorPublishAddress);

        VERIFY_ARE_EQUAL(replicatorAddress, actualListenAddress, L"ReplicatorListenAddress");
        VERIFY_ARE_EQUAL(replicatorAddress, actualPublishAddress, L"ReplicatorPublishAddress");

        factory.Close();
    }
*/

    void Cases::TestNewPrimaryAndSecondaryQueueConfigsUsageWithConflicts()
    {
        ComReplicatorFactory factory(TestReplicatorSettings::GetRoot());
        ComPointer<IFabricStateReplicator> replicator;
        ResetSettingsStructures();

        DWORD initialQueueSize = 8;
        DWORD maxQueueSize = 32;
        DWORD maxQueueMemorySize = 63*1024*1024;

        reSettings_.Flags |= FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_INITIAL_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_MAX_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_MAX_MEMORY_SIZE;

        reSettings_.Flags |= FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_INITIAL_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_MAX_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_MAX_MEMORY_SIZE;

        reSettings_.Flags |= FABRIC_REPLICATOR_REPLICATION_QUEUE_INITIAL_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_REPLICATION_QUEUE_MAX_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_REPLICATION_QUEUE_MAX_MEMORY_SIZE;

        reSettingsEx3_.InitialSecondaryReplicationQueueSize = initialQueueSize*2;
        reSettingsEx3_.MaxSecondaryReplicationQueueSize = maxQueueSize*2;
        reSettingsEx3_.MaxSecondaryReplicationQueueMemorySize = maxQueueMemorySize*2;

        reSettingsEx3_.InitialPrimaryReplicationQueueSize = initialQueueSize;
        reSettingsEx3_.MaxPrimaryReplicationQueueSize = maxQueueSize;
        reSettingsEx3_.MaxPrimaryReplicationQueueMemorySize = maxQueueMemorySize;

        reSettings_.InitialReplicationQueueSize = initialQueueSize*4;
        reSettings_.MaxReplicationQueueSize = maxQueueSize*8;
        reSettingsEx1_.MaxReplicationQueueMemorySize = maxQueueMemorySize*2;

        TestReplicatorSettings::CreateReplicator(factory, &reSettings_, replicator);

        ComPointer<IFabricStateReplicator2> replicator2;
        ComPointer<IFabricReplicatorSettingsResult> settingsResult;

        replicator->QueryInterface(IID_IFabricStateReplicator2, reinterpret_cast<void**>(&replicator2));
        replicator2->GetReplicatorSettings(settingsResult.InitializationAddress());

        FABRIC_REPLICATOR_SETTINGS const * outputResult = settingsResult->get_ReplicatorSettings();
        VerifySettingsForFlags(reSettings_.Flags, outputResult, &reSettings_);
        factory.Close();
    }

    void Cases::TestDynamicUpdates()
    {
        ConfigSettings settings;
        auto configStore = std::make_shared<ConfigSettingsConfigStore>(settings);
        Config::SetConfigStore(configStore);

        ComReplicatorFactory factory(TestReplicatorSettings::GetRoot());
        ComPointer<IFabricStateReplicator> replicator;
        ResetSettingsStructures();

        DWORD initialQueueSize = 8;
        DWORD maxQueueSize = 32;
        DWORD maxQueueMemorySize = 63*1024*1024;

        reSettings_.Flags |= FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_INITIAL_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_MAX_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_MAX_MEMORY_SIZE;

        reSettings_.Flags |= FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_INITIAL_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_MAX_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_MAX_MEMORY_SIZE;

        reSettings_.Flags |= FABRIC_REPLICATOR_REPLICATION_QUEUE_INITIAL_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_REPLICATION_QUEUE_MAX_SIZE;
        reSettings_.Flags |= FABRIC_REPLICATOR_REPLICATION_QUEUE_MAX_MEMORY_SIZE;

        reSettingsEx3_.InitialSecondaryReplicationQueueSize = initialQueueSize*2;
        reSettingsEx3_.MaxSecondaryReplicationQueueSize = maxQueueSize*2;
        reSettingsEx3_.MaxSecondaryReplicationQueueMemorySize = maxQueueMemorySize*2;

        reSettingsEx3_.InitialPrimaryReplicationQueueSize = initialQueueSize;
        reSettingsEx3_.MaxPrimaryReplicationQueueSize = maxQueueSize;
        reSettingsEx3_.MaxPrimaryReplicationQueueMemorySize = maxQueueMemorySize;

        reSettings_.InitialReplicationQueueSize = initialQueueSize*4;
        reSettings_.MaxReplicationQueueSize = maxQueueSize*8;
        reSettingsEx1_.MaxReplicationQueueMemorySize = maxQueueMemorySize*2;

        TestReplicatorSettings::CreateReplicator(factory, &reSettings_, replicator);

        ComPointer<IFabricStateReplicator2> replicator2;
        ComPointer<IFabricReplicatorSettingsResult> settingsResult;

        replicator->QueryInterface(IID_IFabricStateReplicator2, reinterpret_cast<void**>(&replicator2));
        replicator2->GetReplicatorSettings(settingsResult.InitializationAddress());

        FABRIC_REPLICATOR_SETTINGS const * outputResult = settingsResult->get_ReplicatorSettings();
        VerifySettingsForFlags(reSettings_.Flags, outputResult, &reSettings_);
        
        ComReplicator * comReplicator = reinterpret_cast<ComReplicator*>(replicator.GetRawPointer());
        auto configObject = comReplicator->ReplicatorEngine.Config;

        // Now, update some dynamic settings
        {
            UpdateConfig(L"MaxPendingAcknowledgements", L"2", settings, configStore);
            std::this_thread::sleep_for(std::chrono::seconds(2));
            expect(configObject->MaxPendingAcknowledgements == 2) << "MaxPendingAcknowledgementsDynamic_Update" << fatal;
        }

        {
            UpdateConfig(L"CompleteReplicateThreadCount", L"2", settings, configStore);
            std::this_thread::sleep_for(std::chrono::seconds(2));
            expect(configObject->CompleteReplicateThreadCount == 2) << "CompleteReplicateThreadCountDynamic_Update" << fatal;
        }

        {
            UpdateConfig(L"AllowMultipleQuorumSet", L"false", settings, configStore);
            std::this_thread::sleep_for(std::chrono::seconds(2));
            expect(configObject->AllowMultipleQuorumSet == false) << "AllowMultipleQuorumSetDynamic_Update" << fatal;
        }

        {
            UpdateConfig(L"TraceInterval", L"0.01", settings, configStore);
            std::this_thread::sleep_for(std::chrono::seconds(2));
            expect(configObject->TraceInterval == TimeSpan::FromSeconds(0.01)) << "TraceIntervalDynamic_Update" << fatal;
        }
        
        {
            UpdateConfig(L"QueueFullTraceInterval", L"0.01", settings, configStore);
            std::this_thread::sleep_for(std::chrono::seconds(2));
            expect(configObject->QueueFullTraceInterval == TimeSpan::FromSeconds(0.01)) << "QueueFullTraceInterval_Update" << fatal;
        }

        {
            UpdateConfig(L"EnableSlowIdleRestartForVolatile", L"true", settings, configStore);
            std::this_thread::sleep_for(std::chrono::seconds(2));
            expect(configObject->EnableSlowIdleRestartForVolatile == true) << "EnableSlowIdleRestartForVolatile_Update" << fatal;
        }

        {
            UpdateConfig(L"EnableSlowIdleRestartForPersisted", L"false", settings, configStore);
            std::this_thread::sleep_for(std::chrono::seconds(2));
            expect(configObject->EnableSlowIdleRestartForPersisted == false) << "EnableSlowIdleRestartForPersisted_Update1" << fatal;
            UpdateConfig(L"EnableSlowIdleRestartForPersisted", L"true", settings, configStore);
            std::this_thread::sleep_for(std::chrono::seconds(2));
            expect(configObject->EnableSlowIdleRestartForPersisted == true) << "EnableSlowIdleRestartForPersisted_Update2" << fatal;
        }

        {
            UpdateConfig(L"SlowIdleRestartAtQueueUsagePercent", L"99", settings, configStore);
            std::this_thread::sleep_for(std::chrono::seconds(2));
            expect(configObject->SlowIdleRestartAtQueueUsagePercent == 99) << "SlowIdleRestartAtQueueUsagePercent_Update1" << fatal;
        }

        {
            UpdateConfig(L"EnableSlowActiveSecondaryRestartForVolatile", L"true", settings, configStore);
            std::this_thread::sleep_for(std::chrono::seconds(2));
            expect(configObject->EnableSlowActiveSecondaryRestartForVolatile == true) << "EnableSlowActiveSecondaryRestartForVolatile_Update" << fatal;
        }

        {
            UpdateConfig(L"EnableSlowActiveSecondaryRestartForPersisted", L"false", settings, configStore);
            std::this_thread::sleep_for(std::chrono::seconds(2));
            expect(configObject->EnableSlowActiveSecondaryRestartForPersisted == false) << "EnableSlowActiveSecondaryRestartForPersisted_Update1" << fatal;
            UpdateConfig(L"EnableSlowActiveSecondaryRestartForPersisted", L"true", settings, configStore);
            std::this_thread::sleep_for(std::chrono::seconds(2));
            expect(configObject->EnableSlowActiveSecondaryRestartForPersisted == true) << "EnableSlowActiveSecondaryRestartForPersisted_Update2" << fatal;
        }

        {
            UpdateConfig(L"SlowActiveSecondaryRestartAtQueueUsagePercent", L"10", settings, configStore);
            std::this_thread::sleep_for(std::chrono::seconds(2));
            expect(configObject->SlowActiveSecondaryRestartAtQueueUsagePercent == 10) << "SlowActiveSecondaryRestartAtQueueUsagePercent_Update1" << fatal;
        }

        {
            UpdateConfig(L"ActiveSecondaryCountAdditionalToWriteQuorumNotRestaredDueToSlowness", L"50", settings, configStore);
            std::this_thread::sleep_for(std::chrono::seconds(2));
            expect(configObject->ActiveSecondaryCountAdditionalToWriteQuorumNotRestaredDueToSlowness == 50) << "ActiveSecondaryCountAdditionalToWriteQuorumNotRestaredDueToSlowness_Update" << fatal;
        }

        {
            UpdateConfig(L"SlowActiveSecondaryRestartAtAgeOfOldestPrimaryOperation", L"50", settings, configStore);
            std::this_thread::sleep_for(std::chrono::seconds(2));
            expect(configObject->SlowActiveSecondaryRestartAtAgeOfOldestPrimaryOperation == TimeSpan::FromSeconds(50)) << "SlowActiveSecondaryRestartAtAgeOfOldestPrimaryOperation_Update" << fatal;
        }

        {
            UpdateConfig(L"SecondaryProgressRateDecayFactor", L"0.75", settings, configStore);
            std::this_thread::sleep_for(std::chrono::seconds(2));
            expect(configObject->SecondaryProgressRateDecayFactor == 0.75) << "SecondaryProgressRateDecayFactor_Update" << fatal;
        }

        factory.Close();
    }

    static const boost::ut::suite<"TestReplicatorSettingsSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestReplicatorSettingsSuite/TestOldQueueConfigsUsage"_test = [] { Cases().TestOldQueueConfigsUsage(); };
        "TestReplicatorSettingsSuite/TestNewPrimaryQueueConfigsUsage"_test = [] { Cases().TestNewPrimaryQueueConfigsUsage(); };
        "TestReplicatorSettingsSuite/TestNewSecondaryQueueConfigsUsage"_test = [] { Cases().TestNewSecondaryQueueConfigsUsage(); };
        "TestReplicatorSettingsSuite/TestNewPrimaryAndSecondaryQueueConfigsUsage"_test = [] { Cases().TestNewPrimaryAndSecondaryQueueConfigsUsage(); };
        "TestReplicatorSettingsSuite/TestPrimaryQueueConfigsUsageWithConflicts"_test = [] { Cases().TestPrimaryQueueConfigsUsageWithConflicts(); };
        "TestReplicatorSettingsSuite/TestSecondaryQueueConfigsUsageWithConflicts"_test = [] { Cases().TestSecondaryQueueConfigsUsageWithConflicts(); };
        "TestReplicatorSettingsSuite/TestReplicatorListenAndPublishAddressIsDefaultedToOldReplicatorAddress"_test = [] { Cases().TestReplicatorListenAndPublishAddressIsDefaultedToOldReplicatorAddress(); };
        "TestReplicatorSettingsSuite/TestReplicatorListenAndPublishAddress"_test = [] { Cases().TestReplicatorListenAndPublishAddress(); };
        "TestReplicatorSettingsSuite/TestNewPrimaryAndSecondaryQueueConfigsUsageWithConflicts"_test = [] { Cases().TestNewPrimaryAndSecondaryQueueConfigsUsageWithConflicts(); };
        "TestReplicatorSettingsSuite/TestDynamicUpdates"_test = [] { Cases().TestDynamicUpdates(); };
    };
    }

    ComponentRoot const & TestReplicatorSettings::GetRoot()
    {
        static std::shared_ptr<DummyRoot> root = std::make_shared<DummyRoot>();
        return *root;
    }

    bool TestReplicatorSettings::Setup()
    {
        return true;
    }

}
