// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FabricSerializer.h"
#include <cstdint>
#include "ServiceModel/naming/NamingTypes.h"

#include "Common/Config.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace Naming
{
    using namespace Common;
    using namespace Reliability;
    using namespace ServiceModel;

    StringLiteral const TestSource("PartitionedServiceDescriptorTest");    

#define VERIFY(condition, ...) expect(condition) << Common::formatString("{0}", wformatString(__VA_ARGS__).c_str()) << fatal;

#define GET_RC( ResourceName ) \
    Common::StringResource::Get( IDS_NAMING_##ResourceName ) \

    class PartitionedServiceDescriptorTest
    {
    protected:
        PartitionedServiceDescriptorTest() { expect(ClassSetup()) << fatal; }
        bool ClassSetup();

        ServiceDescription CreateServiceDescription(std::wstring const & name, int partitionCount);
        void PartitionedServiceDescriptorTest::CreateServiceGroupDescription(CServiceGroupDescription & description, bool hasPersistedState, std::size_t memberCount, std::size_t metricCount);

        std::wstring placementConstraints_;
        int scaleoutCount_;
        std::vector<Reliability::ServiceLoadMetricDescription> metrics_;
    };


    namespace PartitionedServiceDescriptorTestSuite
    {
    struct Cases : PartitionedServiceDescriptorTest
    {
        void TestServiceContains_UniformInt64();
        void TestServiceContains_Singleton();
        void TestServiceContains_Named();
        void TestGetCuid_UniformInt64();
        void TestGetCuid_Singleton();
        void TestGetCuid_Named();
        void TestGetCuidUnevenPartitions();
        void TestGetCuidOneTinyPartition();
        void TestGetCuidError();
        void TestGetCuidTypeMismatch();
        void TestGetPartitionInfo_UniformInt64();
        void TestGetPartitionInfo_Singleton();
        void TestGetPartitionInfo_Named();
        void TestGetPartitionInfoUneven();
        void TestGetVeryEvenPartitionInfo();
        void TestGetPartitionInfoOneTinyPartition();
        void TestCaseSensitivity();
        void TestCreateFromDescriptions();
        void TestValidations();
        void TestGetAndRangeInLoop();
        void TestCompareWithServiceGroup();
    };

    void Cases::TestServiceContains_UniformInt64()
    {
        Trace.WriteInfo(TestSource, "*** TestServiceContains_UniformInt64");
        auto description = CreateServiceDescription(L"fabric:/Belltown", 4);

        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(description, 20, 100, psd).IsSuccess()) << fatal;
        expect(psd.ServiceContains(PartitionKey(50))) << fatal;
        expect(psd.ServiceContains(PartitionKey(100))) << fatal;
        expect(psd.ServiceContains(PartitionKey(20))) << fatal;
        expect(!(psd.ServiceContains(PartitionKey(19)))) << fatal;
        expect(!(psd.ServiceContains(PartitionKey(101)))) << fatal;

        PartitionedServiceDescriptor psd2;
        expect(PartitionedServiceDescriptor::Create(description, -100, -20, psd2).IsSuccess()) << fatal;
        expect(psd2.ServiceContains(PartitionKey(-100))) << fatal;
        expect(psd2.ServiceContains(PartitionKey(-20))) << fatal;
        expect(psd2.ServiceContains(PartitionKey(-21))) << fatal;
        expect(psd2.ServiceContains(PartitionKey(-99))) << fatal;
        expect(!(psd2.ServiceContains(PartitionKey(-101)))) << fatal;
        expect(!(psd2.ServiceContains(PartitionKey(-19)))) << fatal;

        // type mismatch
        expect(!(psd.ServiceContains(PartitionKey()))) << fatal;
        expect(!(psd.ServiceContains(PartitionKey(L"NamedPartition")))) << fatal;
    }

    void Cases::TestServiceContains_Singleton()
    {
        Trace.WriteInfo(TestSource, "*** TestServiceContains_Singleton");
        auto description = CreateServiceDescription(L"fabric:/Georgetown", 1);

        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(description, psd).IsSuccess()) << fatal;
        expect(psd.ServiceContains(PartitionKey())) << fatal;

        // type mismatch
        expect(!(psd.ServiceContains(PartitionKey(100)))) << fatal;
        expect(!(psd.ServiceContains(PartitionKey(L"NamedPartition")))) << fatal;
    }

    void Cases::TestServiceContains_Named()
    {
        Trace.WriteInfo(TestSource, "*** TestServiceContains_Named");
        auto description = CreateServiceDescription(L"fabric:/Eastlake", 3);
        std::vector<std::wstring> partitionNames;
        partitionNames.push_back(L"Roanoke");
        partitionNames.push_back(L"Yale");
        partitionNames.push_back(L"Fairview");

        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(description, partitionNames, psd).IsSuccess()) << fatal;
        expect(psd.ServiceContains(PartitionKey(L"Roanoke"))) << fatal;
        expect(psd.ServiceContains(PartitionKey(L"Yale"))) << fatal;
        expect(psd.ServiceContains(PartitionKey(L"Fairview"))) << fatal;

        // type mismatch
        expect(!(psd.ServiceContains(PartitionKey(100)))) << fatal;
        expect(!(psd.ServiceContains(PartitionKey()))) << fatal;
    }
        
    void Cases::TestGetCuid_UniformInt64()
    {
        auto description = CreateServiceDescription(L"fabric:/QueenAnne", 4);

        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(description, 20, 100, psd).IsSuccess()) << fatal;
        std::vector<ConsistencyUnitId> cuids = psd.Cuids;
        ConsistencyUnitId cuid;
        expect(psd.TryGetCuid(PartitionKey(20), cuid) && cuids[0] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(21), cuid) && cuids[0] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(28), cuid) && cuids[0] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(39), cuid) && cuids[0] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(40), cuid) && cuids[0] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(41), cuid) && cuids[1] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(59), cuid) && cuids[1] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(60), cuid) && cuids[1] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(61), cuid) && cuids[2] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(66), cuid) && cuids[2] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(79), cuid) && cuids[2] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(80), cuid) && cuids[2] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(81), cuid) && cuids[3] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(90), cuid) && cuids[3] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(99), cuid) && cuids[3] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(100), cuid) && cuids[3] == cuid) << fatal;

        PartitionedServiceDescriptor psd2;
        expect(PartitionedServiceDescriptor::Create(description, -100, -20, psd2).IsSuccess()) << fatal;
        std::vector<ConsistencyUnitId> cuids2 = psd2.Cuids;
        expect(psd2.TryGetCuid(PartitionKey(-100), cuid) && cuids2[0] == cuid) << fatal;
        expect(psd2.TryGetCuid(PartitionKey(-80), cuid) && cuids2[0] == cuid) << fatal;
        expect(psd2.TryGetCuid(PartitionKey(-79), cuid) && cuids2[1] == cuid) << fatal;
        expect(psd2.TryGetCuid(PartitionKey(-60), cuid) && cuids2[1] == cuid) << fatal;
        expect(psd2.TryGetCuid(PartitionKey(-59), cuid) && cuids2[2] == cuid) << fatal;
        expect(psd2.TryGetCuid(PartitionKey(-40), cuid) && cuids2[2] == cuid) << fatal;
        expect(psd2.TryGetCuid(PartitionKey(-39), cuid) && cuids2[3] == cuid) << fatal;
        expect(psd2.TryGetCuid(PartitionKey(-20), cuid) && cuids2[3] == cuid) << fatal;
    }
    
    void Cases::TestGetCuid_Singleton()
    {
        auto description = CreateServiceDescription(L"fabric:/Interbay", 1);

        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(description, psd).IsSuccess()) << fatal;
        std::vector<ConsistencyUnitId> cuids = psd.Cuids;
        ConsistencyUnitId cuid;
        expect(1U == cuids.size()) << fatal;
        expect(psd.TryGetCuid(PartitionKey(), cuid)) << fatal;
        expect(cuids[0] == cuid) << fatal;
    }

    void Cases::TestGetCuid_Named()
    {
        auto description = CreateServiceDescription(L"fabric:/Wallingford", 3);
        std::vector<std::wstring> partitionNames;
        partitionNames.push_back(L"Stone");
        partitionNames.push_back(L"45th");
        partitionNames.push_back(L"Meridian");

        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(description, partitionNames, psd).IsSuccess()) << fatal;
        std::vector<ConsistencyUnitId> cuids = psd.Cuids;
        expect(3U == cuids.size()) << fatal;

        ConsistencyUnitId cuid;
        expect(psd.TryGetCuid(PartitionKey(L"Stone"), cuid) && cuids[0] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(L"45th"), cuid) && cuids[1] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(L"Meridian"), cuid) && cuids[2] == cuid) << fatal;
    }

    void Cases::TestGetCuidUnevenPartitions()
    {
        auto description = CreateServiceDescription(L"fabric:/CapitolHill", 7);

        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(description, 10, 20, psd).IsSuccess()) << fatal;
        std::vector<ConsistencyUnitId> cuids = psd.Cuids;
        ConsistencyUnitId cuid;
        expect(psd.TryGetCuid(PartitionKey(10), cuid) && cuids[0] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(11), cuid) && cuids[0] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(12), cuid) && cuids[1] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(13), cuid) && cuids[1] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(14), cuid) && cuids[2] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(15), cuid) && cuids[2] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(16), cuid) && cuids[3] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(17), cuid) && cuids[3] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(18), cuid) && cuids[4] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(19), cuid) && cuids[5] == cuid) << fatal;
        expect(psd.TryGetCuid(PartitionKey(20), cuid) && cuids[6] == cuid) << fatal;

        PartitionedServiceDescriptor psd2;
        expect(PartitionedServiceDescriptor::Create(description, -20, -10, psd2).IsSuccess()) << fatal;
        std::vector<ConsistencyUnitId> cuids2 = psd2.Cuids;
        expect(psd2.TryGetCuid(PartitionKey(-20), cuid) && cuids2[0] == cuid) << fatal;
        expect(psd2.TryGetCuid(PartitionKey(-19), cuid) && cuids2[0] == cuid) << fatal;
        expect(psd2.TryGetCuid(PartitionKey(-18), cuid) && cuids2[1] == cuid) << fatal;
        expect(psd2.TryGetCuid(PartitionKey(-17), cuid) && cuids2[1] == cuid) << fatal;
        expect(psd2.TryGetCuid(PartitionKey(-16), cuid) && cuids2[2] == cuid) << fatal;
        expect(psd2.TryGetCuid(PartitionKey(-15), cuid) && cuids2[2] == cuid) << fatal;
        expect(psd2.TryGetCuid(PartitionKey(-14), cuid) && cuids2[3] == cuid) << fatal;
        expect(psd2.TryGetCuid(PartitionKey(-13), cuid) && cuids2[3] == cuid) << fatal;
        expect(psd2.TryGetCuid(PartitionKey(-12), cuid) && cuids2[4] == cuid) << fatal;
        expect(psd2.TryGetCuid(PartitionKey(-11), cuid) && cuids2[5] == cuid) << fatal;
        expect(psd2.TryGetCuid(PartitionKey(-10), cuid) && cuids2[6] == cuid) << fatal;
    }

    void Cases::TestGetCuidOneTinyPartition()
    {
        auto description = CreateServiceDescription(L"fabric:/Magnolia", 1);
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(description, 7, 7, psd).IsSuccess()) << fatal;
        std::vector<ConsistencyUnitId> cuids = psd.Cuids;
        ConsistencyUnitId cuid;
        expect(psd.TryGetCuid(PartitionKey(7), cuid) && cuids[0] == cuid) << fatal;
    }

    void Cases::TestGetCuidError()
    {
        auto description = CreateServiceDescription(L"fabric:/Ballard", 4);
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(description, 20, 100, psd).IsSuccess()) << fatal;
        
        ConsistencyUnitId cuid;
        expect(!(psd.TryGetCuid(PartitionKey(19), cuid))) << fatal;
        expect(!(psd.TryGetCuid(PartitionKey(101), cuid))) << fatal;

        PartitionedServiceDescriptor psd2;
        expect(PartitionedServiceDescriptor::Create(description, -100, -20, psd2).IsSuccess()) << fatal;
        expect(!(psd.TryGetCuid(PartitionKey(-19), cuid))) << fatal;
        expect(!(psd.TryGetCuid(PartitionKey(-101), cuid))) << fatal;
    }    

    void Cases::TestGetCuidTypeMismatch()
    {
        auto description = CreateServiceDescription(L"fabric:/Montlake", 4);
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(description, 0, 100, psd).IsSuccess()) << fatal;
        
        ConsistencyUnitId cuid;
        expect(!(psd.TryGetCuid(PartitionKey(), cuid))) << fatal;
        expect(!(psd.TryGetCuid(PartitionKey(L"Broadway"), cuid))) << fatal;
        
        auto description2 = CreateServiceDescription(L"fabric:/Madrona", 1);
        PartitionedServiceDescriptor psd2;
        expect(PartitionedServiceDescriptor::Create(description2, psd2).IsSuccess()) << fatal;
        
        expect(!(psd2.TryGetCuid(PartitionKey(0), cuid))) << fatal;
        expect(!(psd2.TryGetCuid(PartitionKey(L"Denny"), cuid))) << fatal;
        
        auto description3 = CreateServiceDescription(L"fabric:/Broadview", 3);
        std::vector<std::wstring> partitionNames;
        partitionNames.push_back(L"Greenwood");
        partitionNames.push_back(L"120th");
        partitionNames.push_back(L"Westminster");
        PartitionedServiceDescriptor psd3;
        expect(PartitionedServiceDescriptor::Create(description3, partitionNames, psd3).IsSuccess()) << fatal;
        
        expect(!(psd3.TryGetCuid(PartitionKey(), cuid))) << fatal;
        expect(!(psd3.TryGetCuid(PartitionKey(0), cuid))) << fatal;
    }    

    void Cases::TestGetPartitionInfo_UniformInt64()
    {
        auto description = CreateServiceDescription(L"fabric:/SoDo", 4);

        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(description, 20, 100, psd).IsSuccess()) << fatal;
        std::vector<ConsistencyUnitId> cuids = psd.Cuids;
        expect(PartitionInfo(20, 40) == psd.GetPartitionInfo(cuids[0])) << fatal;
        expect(PartitionInfo(41, 60) == psd.GetPartitionInfo(cuids[1])) << fatal;
        expect(PartitionInfo(61, 80) == psd.GetPartitionInfo(cuids[2])) << fatal;
        expect(PartitionInfo(81, 100) == psd.GetPartitionInfo(cuids[3])) << fatal;

        PartitionedServiceDescriptor psd2;
        expect(PartitionedServiceDescriptor::Create(description, -100, -20, psd2).IsSuccess()) << fatal;
        std::vector<ConsistencyUnitId> cuids2 = psd2.Cuids;
        expect(PartitionInfo(-100, -80) == psd2.GetPartitionInfo(cuids2[0])) << fatal;
        expect(PartitionInfo(-79, -60) == psd2.GetPartitionInfo(cuids2[1])) << fatal;
        expect(PartitionInfo(-59, -40) == psd2.GetPartitionInfo(cuids2[2])) << fatal;
        expect(PartitionInfo(-39, -20) == psd2.GetPartitionInfo(cuids2[3])) << fatal;
    }

    void Cases::TestGetPartitionInfo_Singleton()
    {
        auto description = CreateServiceDescription(L"fabric:/SewardPark", 1);

        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(description, psd).IsSuccess()) << fatal;
        std::vector<ConsistencyUnitId> cuids = psd.Cuids;
        expect(PartitionInfo() == psd.GetPartitionInfo(cuids[0])) << fatal;
        expect(PartitionInfo(FABRIC_PARTITION_SCHEME::FABRIC_PARTITION_SCHEME_SINGLETON) == psd.GetPartitionInfo(cuids[0])) << fatal;
    }

    void Cases::TestGetPartitionInfo_Named()
    {
        auto description = CreateServiceDescription(L"fabric:/BeaconHill", 3);
        std::vector<std::wstring> partitionNames;
        partitionNames.push_back(L"McClellan");
        partitionNames.push_back(L"Spokane");
        partitionNames.push_back(L"Graham");
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(description, partitionNames, psd).IsSuccess()) << fatal;

        std::vector<ConsistencyUnitId> cuids = psd.Cuids;
        expect(PartitionInfo(L"McClellan") == psd.GetPartitionInfo(cuids[0])) << fatal;
        expect(PartitionInfo(L"Spokane") == psd.GetPartitionInfo(cuids[1])) << fatal;
        expect(PartitionInfo(L"Graham") == psd.GetPartitionInfo(cuids[2])) << fatal;
    }

    void Cases::TestGetPartitionInfoUneven()
    {
        auto description = CreateServiceDescription(L"fabric:/UDistrict", 7);

        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(description, 10, 20, psd).IsSuccess()) << fatal;
        std::vector<ConsistencyUnitId> cuids = psd.Cuids;
        expect(PartitionInfo(10, 11) == psd.GetPartitionInfo(cuids[0])) << fatal;
        expect(PartitionInfo(12, 13) == psd.GetPartitionInfo(cuids[1])) << fatal;
        expect(PartitionInfo(14, 15) == psd.GetPartitionInfo(cuids[2])) << fatal;
        expect(PartitionInfo(16, 17) == psd.GetPartitionInfo(cuids[3])) << fatal;
        expect(PartitionInfo(18, 18) == psd.GetPartitionInfo(cuids[4])) << fatal;
        expect(PartitionInfo(19, 19) == psd.GetPartitionInfo(cuids[5])) << fatal;
        expect(PartitionInfo(20, 20) == psd.GetPartitionInfo(cuids[6])) << fatal;

        PartitionedServiceDescriptor psd2;
        expect(PartitionedServiceDescriptor::Create(description, -20, -10, psd2).IsSuccess()) << fatal;
        std::vector<ConsistencyUnitId> cuids2 = psd2.Cuids;
        expect(PartitionInfo(-20, -19) == psd2.GetPartitionInfo(cuids2[0])) << fatal;
        expect(PartitionInfo(-18, -17) == psd2.GetPartitionInfo(cuids2[1])) << fatal;
        expect(PartitionInfo(-16, -15) == psd2.GetPartitionInfo(cuids2[2])) << fatal;
        expect(PartitionInfo(-14, -13) == psd2.GetPartitionInfo(cuids2[3])) << fatal;
        expect(PartitionInfo(-12, -12) == psd2.GetPartitionInfo(cuids2[4])) << fatal;
        expect(PartitionInfo(-11, -11) == psd2.GetPartitionInfo(cuids2[5])) << fatal;
        expect(PartitionInfo(-10, -10) == psd2.GetPartitionInfo(cuids2[6])) << fatal;
    }

    void Cases::TestGetVeryEvenPartitionInfo()
    {
        auto description = CreateServiceDescription(L"fabric:/Northgate", 5);
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(description, 50, 99, psd).IsSuccess()) << fatal;
        std::vector<ConsistencyUnitId> cuids = psd.Cuids;

        expect(PartitionInfo(50, 59) == psd.GetPartitionInfo(cuids[0])) << fatal;
        expect(PartitionInfo(60, 69) == psd.GetPartitionInfo(cuids[1])) << fatal;
        expect(PartitionInfo(70, 79) == psd.GetPartitionInfo(cuids[2])) << fatal;
        expect(PartitionInfo(80, 89) == psd.GetPartitionInfo(cuids[3])) << fatal;
        expect(PartitionInfo(90, 99) == psd.GetPartitionInfo(cuids[4])) << fatal;
    }

    void Cases::TestGetPartitionInfoOneTinyPartition()
    {
        auto description = CreateServiceDescription(L"fabric:/GreenLake", 1);
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(description, 21, 21, psd).IsSuccess()) << fatal;
        expect(PartitionInfo(21, 21) == psd.GetPartitionInfo(psd.Cuids[0])) << fatal;
    }

    void Cases::TestCaseSensitivity()
    {
        auto description = CreateServiceDescription(L"fabric:/Interlaken", 1);
        std::vector<std::wstring> partitionNames;
        partitionNames.push_back(L"Boyer");

        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(description, partitionNames, psd).IsSuccess()) << fatal;
        std::vector<ConsistencyUnitId> cuids = psd.Cuids;
        expect(1U == cuids.size()) << fatal;

        ConsistencyUnitId cuid;
        expect(psd.TryGetCuid(PartitionKey(L"Boyer"), cuid) && cuids[0] == cuid) << fatal;
        expect(!(psd.TryGetCuid(PartitionKey(L"boyer"), cuid))) << fatal;
        expect(!(psd.TryGetCuid(PartitionKey(L"BOYER"), cuid))) << fatal;
    }

    void Cases::TestCreateFromDescriptions()
    {
        Trace.WriteInfo(TestSource, "*** TestCreateFromDescriptions");

        auto description = CreateServiceDescription(L"fabric:/TestCreateFromDescriptions", 20);

        PartitionedServiceDescriptor psd1;
        expect(PartitionedServiceDescriptor::Create(description, 0, 199, psd1).IsSuccess()) << fatal;

        std::vector<ConsistencyUnitId> cuids = psd1.Cuids;

        std::vector<ConsistencyUnitDescription> cuDescriptions;
        for (auto iter = cuids.begin(); iter != cuids.end(); ++iter)
        {
            auto info = psd1.GetPartitionInfo(*iter);
            cuDescriptions.push_back(ConsistencyUnitDescription(*iter, info.LowKey, info.HighKey));
        }

        std::shuffle(cuDescriptions.begin(), cuDescriptions.end(), std::mt19937{});

        Trace.WriteInfo(TestSource, "Original: {0}", cuids);
        Trace.WriteInfo(TestSource, "Shuffled: {0}", cuDescriptions);

        PartitionedServiceDescriptor psd2;
        ErrorCode error = PartitionedServiceDescriptor::Create(description, cuDescriptions, psd2);
        expect(error.IsSuccess()) << fatal;

        Trace.WriteInfo(TestSource, "psd1: {0}", psd1);
        Trace.WriteInfo(TestSource, "psd2: {0}", psd2);

        expect(psd1 == psd2) << fatal;

        std::vector<ConsistencyUnitId> const & cuids2 = psd2.Cuids;

        bool cuidsMatched = true;
        for (std::size_t ix = 0; ix < cuids.size(); ++ix)
        {
            if (cuids[ix] != cuids2[ix])
            {
                Trace.WriteWarning(TestSource, "CUID mismatch at {0}: {1}, {2}", ix, cuids[ix], cuids2[ix]);
                cuidsMatched = false;
                break;
            }
        }
        expect(cuidsMatched) << fatal;
    }

    void Cases::TestValidations()
    {
        
        Trace.WriteInfo(TestSource, "*** TestValidations");

        auto description = CreateServiceDescription(L"fabric:/TestValidations", 1);

        ErrorCode error;
        PartitionedServiceDescriptor psd;

        std::vector<Reliability::ServiceLoadMetricDescription> metrics;
        metrics.push_back(Reliability::ServiceLoadMetricDescription());
        description.Metrics = std::move(metrics);
        VERIFY((error = PartitionedServiceDescriptor::Create(description, 0, 0, psd)).IsError(ErrorCodeValue::InvalidArgument), "{0}", psd);
        VERIFY(StringUtility::StartsWith(error.Message, GET_RC( Invalid_Metric )), "{0}", error.Message);

        metrics.clear();
        metrics.push_back(Reliability::ServiceLoadMetricDescription(L"MyMetric", static_cast<FABRIC_SERVICE_LOAD_METRIC_WEIGHT>(FABRIC_SERVICE_LOAD_METRIC_WEIGHT_HIGH + 1), 0u, 0u));
        description.Metrics = std::move(metrics);
        VERIFY((error = PartitionedServiceDescriptor::Create(description, 0, 0, psd)).IsError(ErrorCodeValue::InvalidArgument), "{0}", psd);
        VERIFY(StringUtility::StartsWith(error.Message, GET_RC( Invalid_Metric_Range )), "{0}", error.Message);

        metrics.clear();
        metrics.push_back(Reliability::ServiceLoadMetricDescription(L"MyMetric", static_cast<FABRIC_SERVICE_LOAD_METRIC_WEIGHT>(FABRIC_SERVICE_LOAD_METRIC_WEIGHT_HIGH), 0u, 1u));
        description.Metrics = std::move(metrics);
        VERIFY((error = PartitionedServiceDescriptor::Create(description, 0, 0, psd)).IsError(ErrorCodeValue::InvalidArgument), "{0}", psd);
        VERIFY(StringUtility::StartsWith(error.Message, GET_RC( Invalid_Metric_Load )), "{0}", error.Message);

        description.Metrics = std::vector<Reliability::ServiceLoadMetricDescription>();

        std::vector<Reliability::ServiceCorrelationDescription> correlations;
        correlations.resize(2);
        description.Correlations = std::move(correlations);
        VERIFY((error = PartitionedServiceDescriptor::Create(description, 0, 0, psd)).IsError(ErrorCodeValue::InvalidArgument), "{0}", psd);
        VERIFY(StringUtility::StartsWith(error.Message, GET_RC( Invalid_Affinity_Count )), "{0}", error.Message);

        correlations.push_back(Reliability::ServiceCorrelationDescription(L"fabric:/OtherService", static_cast<FABRIC_SERVICE_CORRELATION_SCHEME>(FABRIC_SERVICE_CORRELATION_SCHEME_NONALIGNED_AFFINITY + 1)));
        description.Correlations = std::move(correlations);
        VERIFY((error = PartitionedServiceDescriptor::Create(description, 0, 0, psd)).IsError(ErrorCodeValue::InvalidArgument), "{0}", psd);
        VERIFY(StringUtility::StartsWith(error.Message, GET_RC( Invalid_Correlation_Scheme )), "{0}", error.Message);

        correlations.resize(1);
        description.Correlations = std::move(correlations);
        VERIFY((error = PartitionedServiceDescriptor::Create(description, 0, 0, psd)).IsError(ErrorCodeValue::InvalidArgument), "{0}", psd);
        VERIFY(StringUtility::StartsWith(error.Message, GET_RC( Invalid_Correlation_Service )), "{0}", error.Message);

        correlations.push_back(Reliability::ServiceCorrelationDescription(L"fabric:/OtherService", FABRIC_SERVICE_CORRELATION_SCHEME_AFFINITY));
        description.Correlations = std::move(correlations);
        description.TargetReplicaSetSize = -1;
        VERIFY((error = PartitionedServiceDescriptor::Create(description, 0, 0, psd)).IsError(ErrorCodeValue::InvalidArgument), "{0}", psd);
        VERIFY(StringUtility::StartsWith(error.Message, GET_RC( Invalid_Correlation )), "{0}", error.Message);

        description.Correlations = std::vector<Reliability::ServiceCorrelationDescription>();
        description.TargetReplicaSetSize = 1;

        description.ApplicationName = L"fabric:/app";
        description.Type = ServiceTypeIdentifier(ServicePackageIdentifier(), L"Type");
        VERIFY((error = PartitionedServiceDescriptor::Create(description, 0, 0, psd)).IsSuccess(), "{0}", psd);

        description.ApplicationName = L"";
        description.Type = ServiceTypeIdentifier(ServicePackageIdentifier(ApplicationIdentifier(L"AppType", 0), L"Package"), L"Type");
        VERIFY((error = PartitionedServiceDescriptor::Create(description, 0, 0, psd)).IsError(ErrorCodeValue::InvalidArgument), "{0}", psd);
        VERIFY(StringUtility::StartsWith(error.Message, GET_RC( Missing_Application_Name )), "{0}", error.Message);

        description.ApplicationName = L"";
        description.Type = ServiceTypeIdentifier(ServicePackageIdentifier(), L"Type");

        description.PlacementConstraints = L"&&||asdf";
        VERIFY((error = PartitionedServiceDescriptor::Create(description, 0, 0, psd)).IsError(ErrorCodeValue::InvalidArgument), "{0}", psd);
        VERIFY(StringUtility::StartsWith(error.Message, GET_RC( Invalid_Placement )), "{0}", error.Message);

        description.PlacementConstraints = L"";

        description.PartitionCount = 0;
        VERIFY((error = PartitionedServiceDescriptor::Create(description, 0, 0, psd)).IsError(ErrorCodeValue::InvalidArgument), "{0}", psd);
        VERIFY(StringUtility::StartsWith(error.Message, GET_RC( Invalid_Partition_Count )), "{0}", error.Message);

        description.PartitionCount = 1;

        description.TargetReplicaSetSize = 0;
        VERIFY((error = PartitionedServiceDescriptor::Create(description, 0, 0, psd)).IsError(ErrorCodeValue::InvalidArgument), "{0}", psd);
        VERIFY(StringUtility::StartsWith(error.Message, GET_RC( Invalid_Target_Replicas )), "{0}", error.Message);


        description.PartitionCount = 1;
        description.TargetReplicaSetSize = 1;
        VERIFY((error = PartitionedServiceDescriptor::Create(description, 0, 0, psd)).IsSuccess(), "{0}", psd);

        psd.Test_SetPartitionScheme(FABRIC_PARTITION_SCHEME_SINGLETON);
        psd.MutableService.PartitionCount = 2;
        VERIFY((error = psd.ValidateSkipName()).IsError(ErrorCodeValue::InvalidArgument), "{0}", psd);
        VERIFY(StringUtility::StartsWith(error.Message, GET_RC( Invalid_Singleton )), "{0}", error.Message);

        psd.Test_SetPartitionScheme(FABRIC_PARTITION_SCHEME_UNIFORM_INT64_RANGE);
        psd.Test_SetLowRange(1);
        psd.Test_SetHighRange(0);
        VERIFY((error = psd.ValidateSkipName()).IsError(ErrorCodeValue::InvalidArgument), "{0}", psd);
        VERIFY(StringUtility::StartsWith(error.Message, GET_RC( Invalid_Range )), "{0}", error.Message);

        psd.MutableService.PartitionCount = 3;
        psd.Test_SetLowRange(0);
        psd.Test_SetHighRange(1);
        VERIFY((error = psd.ValidateSkipName()).IsError(ErrorCodeValue::InvalidArgument), "{0}", psd);
        VERIFY(StringUtility::StartsWith(error.Message, GET_RC( Invalid_Range_Count )), "{0}", error.Message);

        psd.Test_SetPartitionScheme(FABRIC_PARTITION_SCHEME_NAMED);
        psd.MutableService.PartitionCount = 1;
        psd.Test_SetNames(std::vector<std::wstring>());
        VERIFY((error = psd.ValidateSkipName()).IsError(ErrorCodeValue::InvalidArgument), "{0}", psd);
        VERIFY(StringUtility::StartsWith(error.Message, GET_RC( Invalid_Names_Count )), "{0}", error.Message);

        std::vector<std::wstring> partitionNames;
        partitionNames.push_back(L"");
        auto expectedErrorMsg = wformatString(GET_RC( Invalid_Partition_Names ), partitionNames);
        psd.Test_SetNames(std::move(partitionNames));
        VERIFY((error = psd.ValidateSkipName()).IsError(ErrorCodeValue::InvalidArgument), "{0}", psd);
        VERIFY(error.Message == expectedErrorMsg, "{0}", error.Message);

        partitionNames.push_back(L"pName");
        partitionNames.push_back(L"pName");
        expectedErrorMsg = wformatString(GET_RC( Invalid_Partition_Names ), partitionNames);
        psd.MutableService.PartitionCount = 2;
        psd.Test_SetNames(std::move(partitionNames));
        VERIFY((error = psd.ValidateSkipName()).IsError(ErrorCodeValue::InvalidArgument), "{0}", psd);
        VERIFY(error.Message == expectedErrorMsg, "{0}", error.Message);

        psd.Test_SetPartitionScheme(FABRIC_PARTITION_SCHEME_SINGLETON);
        psd.MutableService.PartitionCount = 1;
        psd.Test_SetLowRange(0);
        psd.Test_SetHighRange(0);

        psd.MutableService.IsStateful = true;
        psd.MutableService.MinReplicaSetSize = 0;
        VERIFY((error = psd.ValidateSkipName()).IsError(ErrorCodeValue::InvalidArgument), "{0}", psd);
        VERIFY(StringUtility::StartsWith(error.Message, GET_RC( Invalid_Minimum_Replicas )), "{0}", error.Message);

        psd.MutableService.TargetReplicaSetSize = 3;
        psd.MutableService.MinReplicaSetSize = 4;
        VERIFY((error = psd.ValidateSkipName()).IsError(ErrorCodeValue::InvalidArgument), "{0}", psd);
        VERIFY(StringUtility::StartsWith(error.Message, GET_RC( Invalid_Minimum_Target )), "{0}", error.Message);
    }

    void Cases::TestGetAndRangeInLoop()
    {
        // this test ensures the return values of GetCuid and
        // GetPartitionInfo are consistent with respect to each other
        
        for (int partitionCount = 1; partitionCount <= 100; ++partitionCount)
        {
            auto description = CreateServiceDescription(L"fabric:/Greenwood", partitionCount);
            for (std::int64_t low = 0; low <= 1; ++low)
            {
                for (std::int64_t high = low + partitionCount - 1; high <= partitionCount + 100U; ++high)
                {
                    PartitionedServiceDescriptor psd;
                    expect(PartitionedServiceDescriptor::Create(description, low, high, psd).IsSuccess()) << fatal;
                    for (std::int64_t toTest = low; toTest <= high; ++toTest)
                    {
                        ConsistencyUnitId cuid;
                        bool success = psd.TryGetCuid(PartitionKey(toTest), cuid);

                        // Only print verification failures
                        if (!success)
                        {
                            expect(psd.TryGetCuid(PartitionKey(toTest), cuid)) << fatal;
                        }

                        PartitionInfo range = psd.GetPartitionInfo(cuid);

                        // Only print verification failures
                        if (!range.RangeContains(PartitionKey(toTest)))
                        {
                            expect(range.RangeContains(PartitionKey(toTest))) << fatal;
                        }
                    }

                    std::int64_t negativeLow = low - 150;
                    std::int64_t negativeHigh = high - 150;

                    PartitionedServiceDescriptor psd2;
                    expect(PartitionedServiceDescriptor::Create(description, negativeLow, negativeHigh, psd2).IsSuccess()) << fatal;
                    for (std::int64_t toTest = negativeLow; toTest <= negativeHigh; ++toTest)
                    {
                        ConsistencyUnitId cuid;
                        bool success = psd2.TryGetCuid(PartitionKey(toTest), cuid);
                        
                        // Only print verification failures
                        if (!success)
                        {
                            expect(psd2.TryGetCuid(PartitionKey(toTest), cuid)) << fatal;
                        }
                        PartitionInfo range = psd2.GetPartitionInfo(cuid);

                        // Only print verification failures
                        if (!range.RangeContains(PartitionKey(toTest)))
                        {
                            expect(range.RangeContains(PartitionKey(toTest))) << fatal;
                        }
                    }
                }
            }
        }
    }

    void Cases::TestCompareWithServiceGroup()
    {        
        // check equality
        for (std::size_t count = 1; count < 4; ++count)
        {
            CServiceGroupDescription first;
            CServiceGroupDescription second;

            CreateServiceGroupDescription(first, true, count, 2 * count);
            CreateServiceGroupDescription(second, true, count, 2 * count);

            expect(CServiceGroupDescription::Equals(first, first, true).IsSuccess()) << fatal;
            expect(CServiceGroupDescription::Equals(second, second, true).IsSuccess()) << fatal;

            expect(CServiceGroupDescription::Equals(first, second, true).IsSuccess()) << fatal;
            expect(CServiceGroupDescription::Equals(second, first, true).IsSuccess()) << fatal;
            expect(!(CServiceGroupDescription::Equals(first, second, false).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(second, first, false).IsSuccess())) << fatal;

            std::vector<std::byte> serializedFirst;
            std::vector<std::byte> serializedSecond;

            expect(FabricSerializer::Serialize(&first, serializedFirst).IsSuccess()) << fatal;
            expect(FabricSerializer::Serialize(&second, serializedSecond).IsSuccess()) << fatal;

            expect(CServiceGroupDescription::Equals(serializedFirst, serializedFirst, true).IsSuccess()) << fatal;
            expect(CServiceGroupDescription::Equals(serializedSecond, serializedSecond, true).IsSuccess()) << fatal;

            expect(CServiceGroupDescription::Equals(serializedFirst, serializedSecond, true).IsSuccess()) << fatal;
            expect(CServiceGroupDescription::Equals(serializedSecond, serializedFirst, true).IsSuccess()) << fatal;
            expect(!(CServiceGroupDescription::Equals(serializedFirst, serializedSecond, false).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(serializedSecond, serializedFirst, false).IsSuccess())) << fatal;

            ServiceDescription description = CreateServiceDescription(L"fabric:/application/group", 1);

            PartitionedServiceDescriptor firstPSD;
            expect(PartitionedServiceDescriptor::Create(description, firstPSD).IsSuccess()) << fatal;
            PartitionedServiceDescriptor secondPSD;
            expect(PartitionedServiceDescriptor::Create(description, secondPSD).IsSuccess()) << fatal;

            firstPSD = PartitionedServiceDescriptor(firstPSD, std::move(serializedFirst));
            secondPSD = PartitionedServiceDescriptor(secondPSD, std::move(serializedSecond));

            firstPSD.IsServiceGroup = true;
            secondPSD.IsServiceGroup = true;
            
            expect(firstPSD == secondPSD) << fatal;
            expect(secondPSD == firstPSD) << fatal;
        }

        // check inequality (member missing)
        for (std::size_t count = 1; count < 4; ++count)
        {
            CServiceGroupDescription first;
            CServiceGroupDescription second;

            CreateServiceGroupDescription(first, true, count, 2 * count);
            CreateServiceGroupDescription(second, true, count, 2 * count);

            second.ServiceGroupMemberData.erase(std::begin(second.ServiceGroupMemberData));

            expect(!(CServiceGroupDescription::Equals(first, second, true).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(second, first, true).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(first, second, false).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(second, first, false).IsSuccess())) << fatal;

            std::vector<std::byte> serializedFirst;
            std::vector<std::byte> serializedSecond;

            expect(FabricSerializer::Serialize(&first, serializedFirst).IsSuccess()) << fatal;
            expect(FabricSerializer::Serialize(&second, serializedSecond).IsSuccess()) << fatal;

            expect(!(CServiceGroupDescription::Equals(serializedFirst, serializedSecond, true).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(serializedSecond, serializedFirst, true).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(serializedFirst, serializedSecond, false).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(serializedSecond, serializedFirst, false).IsSuccess())) << fatal;

            ServiceDescription description = CreateServiceDescription(L"fabric:/application/group", 1);

            PartitionedServiceDescriptor firstPSD;
            expect(PartitionedServiceDescriptor::Create(description, firstPSD).IsSuccess()) << fatal;
            PartitionedServiceDescriptor secondPSD;
            expect(PartitionedServiceDescriptor::Create(description, secondPSD).IsSuccess()) << fatal;
            
            firstPSD = PartitionedServiceDescriptor(firstPSD, std::move(serializedFirst));
            secondPSD = PartitionedServiceDescriptor(secondPSD, std::move(serializedSecond));

            firstPSD.IsServiceGroup = true;
            secondPSD.IsServiceGroup = true;

            expect(!(firstPSD == secondPSD)) << fatal;
            expect(!(secondPSD == firstPSD)) << fatal;
        }

        // check inequality (member different)
        for (std::size_t count = 1; count < 4; ++count)
        {
            CServiceGroupDescription first;
            CServiceGroupDescription second;

            CreateServiceGroupDescription(first, true, count, 2 * count);
            CreateServiceGroupDescription(second, true, count, 2 * count);

            second.ServiceGroupMemberData[0].ServiceName = L"other";

            expect(!(CServiceGroupDescription::Equals(first, second, true).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(second, first, true).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(first, second, false).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(second, first, false).IsSuccess())) << fatal;

            std::vector<std::byte> serializedFirst;
            std::vector<std::byte> serializedSecond;

            expect(FabricSerializer::Serialize(&first, serializedFirst).IsSuccess()) << fatal;
            expect(FabricSerializer::Serialize(&second, serializedSecond).IsSuccess()) << fatal;

            expect(!(CServiceGroupDescription::Equals(serializedFirst, serializedSecond, true).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(serializedSecond, serializedFirst, true).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(serializedFirst, serializedSecond, false).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(serializedSecond, serializedFirst, false).IsSuccess())) << fatal;

            ServiceDescription description = CreateServiceDescription(L"fabric:/application/group", 1);

            PartitionedServiceDescriptor firstPSD;
            expect(PartitionedServiceDescriptor::Create(description, firstPSD).IsSuccess()) << fatal;
            PartitionedServiceDescriptor secondPSD;
            expect(PartitionedServiceDescriptor::Create(description, secondPSD).IsSuccess()) << fatal;

            firstPSD = PartitionedServiceDescriptor(firstPSD, std::move(serializedFirst));
            secondPSD = PartitionedServiceDescriptor(secondPSD, std::move(serializedSecond));

            firstPSD.IsServiceGroup = true;
            secondPSD.IsServiceGroup = true;
            
            expect(!(firstPSD == secondPSD)) << fatal;
            expect(!(secondPSD == firstPSD)) << fatal;
        }

        // check inequality (metric missing)
        for (std::size_t count = 1; count < 4; ++count)
        {
            CServiceGroupDescription first;
            CServiceGroupDescription second;

            CreateServiceGroupDescription(first, true, count, 2 * count);
            CreateServiceGroupDescription(second, true, count, 2 * count);

            second.ServiceGroupMemberData[0].Metrics.erase(std::begin(second.ServiceGroupMemberData[0].Metrics));

            expect(!(CServiceGroupDescription::Equals(first, second, true).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(second, first, true).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(first, second, false).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(second, first, false).IsSuccess())) << fatal;

            std::vector<std::byte> serializedFirst;
            std::vector<std::byte> serializedSecond;

            expect(FabricSerializer::Serialize(&first, serializedFirst).IsSuccess()) << fatal;
            expect(FabricSerializer::Serialize(&second, serializedSecond).IsSuccess()) << fatal;

            expect(!(CServiceGroupDescription::Equals(serializedFirst, serializedSecond, true).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(serializedSecond, serializedFirst, true).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(serializedFirst, serializedSecond, false).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(serializedSecond, serializedFirst, false).IsSuccess())) << fatal;

            ServiceDescription description = CreateServiceDescription(L"fabric:/application/group", 1);

            PartitionedServiceDescriptor firstPSD;
            expect(PartitionedServiceDescriptor::Create(description, firstPSD).IsSuccess()) << fatal;
            PartitionedServiceDescriptor secondPSD;
            expect(PartitionedServiceDescriptor::Create(description, secondPSD).IsSuccess()) << fatal;

            firstPSD = PartitionedServiceDescriptor(firstPSD, std::move(serializedFirst));
            secondPSD = PartitionedServiceDescriptor(secondPSD, std::move(serializedSecond));

            firstPSD.IsServiceGroup = true;
            secondPSD.IsServiceGroup = true;
            
            expect(!(firstPSD == secondPSD)) << fatal;
            expect(!(secondPSD == firstPSD)) << fatal;
        }

        // check inequality (metric different)
        for (std::size_t count = 1; count < 4; ++count)
        {
            CServiceGroupDescription first;
            CServiceGroupDescription second;

            CreateServiceGroupDescription(first, true, count, 2 * count);
            CreateServiceGroupDescription(second, true, count, 2 * count);

            second.ServiceGroupMemberData[0].Metrics[0].Name = L"other";

            expect(!(CServiceGroupDescription::Equals(first, second, true).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(second, first, true).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(first, second, false).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(second, first, false).IsSuccess())) << fatal;

            std::vector<std::byte> serializedFirst;
            std::vector<std::byte> serializedSecond;

            expect(FabricSerializer::Serialize(&first, serializedFirst).IsSuccess()) << fatal;
            expect(FabricSerializer::Serialize(&second, serializedSecond).IsSuccess()) << fatal;

            expect(!(CServiceGroupDescription::Equals(serializedFirst, serializedSecond, true).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(serializedSecond, serializedFirst, true).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(serializedFirst, serializedSecond, false).IsSuccess())) << fatal;
            expect(!(CServiceGroupDescription::Equals(serializedSecond, serializedFirst, false).IsSuccess())) << fatal;

            ServiceDescription description = CreateServiceDescription(L"fabric:/application/group", 1);

            PartitionedServiceDescriptor firstPSD;
            expect(PartitionedServiceDescriptor::Create(description, firstPSD).IsSuccess()) << fatal;
            PartitionedServiceDescriptor secondPSD;
            expect(PartitionedServiceDescriptor::Create(description, secondPSD).IsSuccess()) << fatal;

            firstPSD = PartitionedServiceDescriptor(firstPSD, std::move(serializedFirst));
            secondPSD = PartitionedServiceDescriptor(secondPSD, std::move(serializedSecond));

            firstPSD.IsServiceGroup = true;
            secondPSD.IsServiceGroup = true;
            
            expect(!(firstPSD == secondPSD)) << fatal;
            expect(!(secondPSD == firstPSD)) << fatal;
        }
    }

    static const boost::ut::suite<"PartitionedServiceDescriptorTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "PartitionedServiceDescriptorTestSuite/TestServiceContains_UniformInt64"_test = [] { Cases().TestServiceContains_UniformInt64(); };
        "PartitionedServiceDescriptorTestSuite/TestServiceContains_Singleton"_test = [] { Cases().TestServiceContains_Singleton(); };
        "PartitionedServiceDescriptorTestSuite/TestServiceContains_Named"_test = [] { Cases().TestServiceContains_Named(); };
        "PartitionedServiceDescriptorTestSuite/TestGetCuid_UniformInt64"_test = [] { Cases().TestGetCuid_UniformInt64(); };
        "PartitionedServiceDescriptorTestSuite/TestGetCuid_Singleton"_test = [] { Cases().TestGetCuid_Singleton(); };
        "PartitionedServiceDescriptorTestSuite/TestGetCuid_Named"_test = [] { Cases().TestGetCuid_Named(); };
        "PartitionedServiceDescriptorTestSuite/TestGetCuidUnevenPartitions"_test = [] { Cases().TestGetCuidUnevenPartitions(); };
        "PartitionedServiceDescriptorTestSuite/TestGetCuidOneTinyPartition"_test = [] { Cases().TestGetCuidOneTinyPartition(); };
        "PartitionedServiceDescriptorTestSuite/TestGetCuidError"_test = [] { Cases().TestGetCuidError(); };
        "PartitionedServiceDescriptorTestSuite/TestGetCuidTypeMismatch"_test = [] { Cases().TestGetCuidTypeMismatch(); };
        "PartitionedServiceDescriptorTestSuite/TestGetPartitionInfo_UniformInt64"_test = [] { Cases().TestGetPartitionInfo_UniformInt64(); };
        "PartitionedServiceDescriptorTestSuite/TestGetPartitionInfo_Singleton"_test = [] { Cases().TestGetPartitionInfo_Singleton(); };
        "PartitionedServiceDescriptorTestSuite/TestGetPartitionInfo_Named"_test = [] { Cases().TestGetPartitionInfo_Named(); };
        "PartitionedServiceDescriptorTestSuite/TestGetPartitionInfoUneven"_test = [] { Cases().TestGetPartitionInfoUneven(); };
        "PartitionedServiceDescriptorTestSuite/TestGetVeryEvenPartitionInfo"_test = [] { Cases().TestGetVeryEvenPartitionInfo(); };
        "PartitionedServiceDescriptorTestSuite/TestGetPartitionInfoOneTinyPartition"_test = [] { Cases().TestGetPartitionInfoOneTinyPartition(); };
        "PartitionedServiceDescriptorTestSuite/TestCaseSensitivity"_test = [] { Cases().TestCaseSensitivity(); };
        "PartitionedServiceDescriptorTestSuite/TestCreateFromDescriptions"_test = [] { Cases().TestCreateFromDescriptions(); };
        "PartitionedServiceDescriptorTestSuite/TestValidations"_test = [] { Cases().TestValidations(); };
        "PartitionedServiceDescriptorTestSuite/TestGetAndRangeInLoop"_test = [] { Cases().TestGetAndRangeInLoop(); };
        "PartitionedServiceDescriptorTestSuite/TestCompareWithServiceGroup"_test = [] { Cases().TestCompareWithServiceGroup(); };
    };
    }

    bool PartitionedServiceDescriptorTest::ClassSetup()
    {
        Config config;
        placementConstraints_ = L"";
        scaleoutCount_ = 0;
        metrics_ = std::vector<Reliability::ServiceLoadMetricDescription>();

        return true;
    }


    void PartitionedServiceDescriptorTest::CreateServiceGroupDescription(CServiceGroupDescription & description, bool hasPersistedState, std::size_t memberCount, std::size_t metricCount)
    {
        description.HasPersistedState = hasPersistedState;

        for (std::size_t i = 0; i < memberCount; ++i)
        {
            CServiceGroupMemberDescription member;
            
            std::wstring memberName;
            StringWriter name(memberName);
            name.Write("fabric:/application/group#member{0}", i);
            
            member.ServiceName = std::move(memberName);

            std::wstring typeName;
            StringWriter type(memberName);
            type.Write("MemberType{0}", i);

            member.ServiceType = std::move(typeName);

            member.ServiceDescriptionType = (i % 2) ? FABRIC_SERVICE_DESCRIPTION_KIND_STATELESS : FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL;

            member.Identifier = Guid::NewGuid().AsGUID();

            for (std::size_t j = 0; j < i; ++j)
            {
                member.ServiceGroupMemberInitializationData.push_back((std::byte)(j % 255));
            }

            for (std::size_t j = 0; j < metricCount; j++)
            {
                CServiceGroupMemberLoadMetricDescription metric;

                std::wstring metricName;
                StringWriter temp(metricName);
                temp.Write("Metric{0}", i);

                metric.PrimaryDefaultLoad = (unsigned int)(2 * i);
                metric.SecondaryDefaultLoad = (unsigned int)i;
                metric.Weight = FABRIC_SERVICE_LOAD_METRIC_WEIGHT_LOW;

                member.Metrics.push_back(metric);
            }

            description.ServiceGroupMemberData.push_back(member);
        }
    }

    ServiceDescription PartitionedServiceDescriptorTest::CreateServiceDescription(
        std::wstring const & name,
        int partitionCount)
    {
        return ServiceDescription(
            name,
            0,
            0,
            partitionCount, 
            1,  // replica count 
            1,  // min write
            false,  // is stateful
            false,  // has persisted
            TimeSpan::Zero,
            TimeSpan::Zero,
            TimeSpan::Zero,
            ServiceModel::ServiceTypeIdentifier(ServiceModel::ServicePackageIdentifier(), L"PsdTestType"), 
            std::vector<Reliability::ServiceCorrelationDescription>(),
            L"",    // placement constraints
            0, 
            std::vector<Reliability::ServiceLoadMetricDescription>(),
            0,
            std::vector<std::byte>());
    }

}
