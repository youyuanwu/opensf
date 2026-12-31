// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TraceEventWriter.h"
#include <cstdint>
#include "TestTypes.h"
#include "ManagerTypes.h"
#include "FailoverUnitTypes.h"
#include "ApplicationTypes.h"
#include "CacheTypes.h"
#include "Common/WaitHandle.h"
#include "Reliability/Failover/common/ReplicaListMessageBody.h"
#include "Reliability/Failover/common/ServiceTypeNotificationRequestMessageBody.h"
#include "Reliability/Failover/common/ServiceTypeNotificationReplyMessageBody.h"
#include "EventSource.Message.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace FailoverManagerUnitTest
{
    using namespace Common;
    using namespace Client;
    using namespace Reliability;
    using namespace Reliability::FailoverManagerComponent;
    using namespace Federation;

    class TestServiceCache
    {
    protected:

        TestServiceCache() { expect(MethodSetup()) << fatal; }
        bool MethodSetup();

        ~TestServiceCache() { expect(MethodCleanup()) << fatal; }
        bool MethodCleanup();

        ComponentRootSPtr root_;
        FailoverManagerSPtr fm_;
    };

    namespace TestServiceCacheSuite
    {
    struct Cases : TestServiceCache
    {
        void CreateServiceTest();
        void CreateServiceAsyncTest();
    };

    void Cases::CreateServiceTest()
    {
        FailoverManager & fm = *fm_;

        ServiceModel::ApplicationIdentifier appId;
        ServiceModel::ApplicationIdentifier::FromString(L"TestApp_App0", appId);

        std::wstring serviceTypeName = L"TestServiceType";
        ServiceModel::ServiceTypeIdentifier typeId(ServiceModel::ServicePackageIdentifier(appId, L"TestPackage"), serviceTypeName);

        AutoResetEvent wait(false);

        std::int64_t maxServiceCount = 1000;
        std::atomic<std::int64_t> currentServiceCount{0};

        std::int64_t maxThreadCount = 50;
        std::atomic<std::int64_t> activeThreadCount{maxThreadCount};

        for (int i = 0; i < maxThreadCount; i++)
        {
            auto root = fm.CreateComponentRoot();
            Threadpool::Post([&fm, &typeId, &maxServiceCount, &currentServiceCount, &activeThreadCount, &wait, root]()
            {
                for (;;)
                {
                    auto const number = ++currentServiceCount;
                    if (number > maxServiceCount) { break; }
                    std::wstring serviceName = L"CreateServiceTest" + StringUtility::ToWString<std::int64_t>(number);

                    ServiceDescription serviceDescription(
                        serviceName,
                        0, // Instance
                        0, // UpdateVersion
                        1, // PartitionCount
                        3, // TargetReplicaSetSize
                        2, // MinReplicaSetSize
                        true, // IsStateful
                        true, // HasPersistedState
                        TimeSpan::FromSeconds(60.0), // ReplicaRestartWaitDuration
                        TimeSpan::MaxValue, // QuorumLossWaitDuration
                        TimeSpan::FromSeconds(300.0), // StandByReplicaKeepDuration
                        typeId, // ServiceTypeId
                        std::vector<ServiceCorrelationDescription>(),
                        std::wstring(), // PlacementConstraints
                        0, // ScaleoutCount
                        std::vector<ServiceLoadMetricDescription>(),
                        0, // DefaultMoveCost
                        std::vector<std::byte>());

                    std::vector<ConsistencyUnitDescription> consistencyUnitDescriptions;
                    consistencyUnitDescriptions.push_back(ConsistencyUnitDescription(Guid::NewGuid()));

                    ActivityId activityId(Guid::NewGuid());
                    fm.MessageEvents.CreateServiceRequest(activityId, serviceDescription.Name, serviceDescription.Instance);

                    ErrorCode error = fm.ServiceCacheObj.CreateService(std::move(serviceDescription), std::move(consistencyUnitDescriptions), false /* IsCreateFromRebuild */);

                    fm.MessageEvents.CreateServiceReply(activityId, error);
                }

                if (--activeThreadCount == 0)
                {
                    wait.Set();
                }
            });
        }

        wait.WaitOne();
    }

    void Cases::CreateServiceAsyncTest()
    {
        FailoverManager & fm = *fm_;

        ServiceModel::ApplicationIdentifier appId;
        ServiceModel::ApplicationIdentifier::FromString(L"TestApp_App0", appId);

        std::wstring serviceTypeName = L"TestServiceType";
        ServiceModel::ServiceTypeIdentifier typeId(ServiceModel::ServicePackageIdentifier(appId, L"TestPackage"), serviceTypeName);

        std::int64_t maxServiceCount = 1000;
        std::atomic<std::int64_t> currentServiceCount{0};
        std::atomic<std::int64_t> createdServiceCount{0};

        std::int64_t maxThreadCount = 50;
        std::atomic<std::int64_t> activeThreadCount{maxThreadCount};

        AutoResetEvent threadWait(false);
        AutoResetEvent serviceWait(false);

        for (int i = 0; i < maxThreadCount; i++)
        {
            auto root = fm.CreateComponentRoot();
            Threadpool::Post([&fm, &typeId, &maxServiceCount, &currentServiceCount, &createdServiceCount, &activeThreadCount, &threadWait, &serviceWait, root]()
            {
                for (;;)
                {
                    auto const number = ++currentServiceCount;
                    if (number > maxServiceCount) { break; }
                    std::wstring serviceName = L"CreateServiceAsyncTest" + StringUtility::ToWString<std::int64_t>(number);

                    ServiceDescription serviceDescription(
                        serviceName,
                        0, // Instance
                        0, // UpdateVersion
                        1, // PartitionCount
                        3, // TargetReplicaSetSize
                        2, // MinReplicaSetSize
                        true, // IsStateful
                        true, // HasPersistedState
                        TimeSpan::FromSeconds(60.0), // ReplicaRestartWaitDuration
                        TimeSpan::MaxValue, // QuorumLossWaitDuration
                        TimeSpan::FromSeconds(300.0), // StandByReplicaKeepDuration
                        typeId, // ServiceTypeId
                        std::vector<ServiceCorrelationDescription>(),
                        std::wstring(), // PlacementConstraints
                        0, // ScaleoutCount
                        std::vector<ServiceLoadMetricDescription>(),
                        0, // DefaultMoveCost
                        std::vector<std::byte>());

                    std::vector<ConsistencyUnitDescription> consistencyUnitDescriptions;
                    consistencyUnitDescriptions.push_back(ConsistencyUnitDescription(Guid::NewGuid()));

                    ActivityId activityId(Guid::NewGuid());
                    fm.MessageEvents.CreateServiceRequest(activityId, serviceDescription.Name, serviceDescription.Instance);

                    fm.ServiceCacheObj.BeginCreateService(
                        std::move(serviceDescription),
                        std::move(consistencyUnitDescriptions),
                        false, /* IsCreateFromRebuild */
                        false, /* IsServiceUpdateNeeded */
                        [&fm, &activityId, &maxServiceCount, &createdServiceCount, &serviceWait, root](AsyncOperationSPtr const& operation)
                        {
                            ErrorCode error = fm.ServiceCacheObj.EndCreateService(operation);

                            fm.MessageEvents.CreateServiceReply(activityId, error);

                            if (++createdServiceCount == maxServiceCount)
                            {
                                serviceWait.Set();
                            }
                        },
                        fm.CreateAsyncOperationRoot());
                }

                if (--activeThreadCount == 0)
                {
                    threadWait.Set();
                }
            });
        }

        threadWait.WaitOne();
        serviceWait.WaitOne();
    }

    static const boost::ut::suite<"TestServiceCacheSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestServiceCacheSuite/CreateServiceTest"_test = [] { Cases().CreateServiceTest(); };
        "TestServiceCacheSuite/CreateServiceAsyncTest"_test = [] { Cases().CreateServiceAsyncTest(); };
    };
    }

    bool TestServiceCache::MethodSetup()
    {
        FailoverConfig::Test_Reset();
        FailoverConfig & config = FailoverConfig::GetConfig();
        config.ServiceLocationBroadcastInterval = TimeSpan::MaxValue;
        config.IsTestMode = true;
        config.DummyPLBEnabled = true;

        root_ = std::make_shared<ComponentRoot>();
        fm_ = TestHelper::CreateFauxFM(*root_);

        return true;
    }

    bool TestServiceCache::MethodCleanup()
    {
        FailoverConfig::Test_Reset();

        return true;
    }

}
