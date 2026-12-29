// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/PerformanceCounter.h"
#include <iterator>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include <stddef.h>
#include "Common/Guid.h"
#include "Common/macro.h"

#include "Common/PerformanceCounterSetInstanceType.h"
#include "Common/PerformanceCounterType.h"
#include "Common/PerformanceCounterData.h"
#include "Common/PerformanceProvider.h"
#include "Common/PerformanceProviderCollection.h"
#include "Common/PerformanceCounterDefinition.h"
#include "Common/PerformanceCounterSetInstance.h"
#include "Common/PerformanceCounterSet.h"
#include "Common/PerformanceCounterSetDefinition.h"
#include "Common/PerformanceProviderDefinition.h"

import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    Guid testCounterSet1Id(L"B11EA2D6-F1E0-4C4B-9C26-F304AC4B1462");

    class TestCounterSet1
    {
        DENY_COPY(TestCounterSet1)

        BEGIN_COUNTER_SET_DEFINITION(L"B11EA2D6-F1E0-4C4B-9C26-F304AC4B1462", L"B11EA2D6-F1E0-4C4B-9C26-F304AC4B1462", L"B11EA2D6-F1E0-4C4B-9C26-F304AC4B1462", PerformanceCounterSetInstanceType::Multiple)
            COUNTER_DEFINITION(1, PerformanceCounterType::RawBase64, L"counter1", L"counter1 description")
            COUNTER_DEFINITION(2, PerformanceCounterType::AverageBase, L"counter2", L"", noDisplay)
            COUNTER_DEFINITION_WITH_BASE(3, 2, PerformanceCounterType::AverageTimer32, L"counter3", L"counter3 description")
        END_COUNTER_SET_DEFINITION()

        DECLARE_COUNTER_INSTANCE(Count)
        DECLARE_COUNTER_INSTANCE(TimerBase)
        DECLARE_COUNTER_INSTANCE(Timer)

        BEGIN_COUNTER_SET_INSTANCE(TestCounterSet1)
            DEFINE_COUNTER_INSTANCE(Count, 1)
            DEFINE_COUNTER_INSTANCE(TimerBase, 2)
            DEFINE_COUNTER_INSTANCE(Timer, 3)
        END_COUNTER_SET_INSTANCE()

    public:

        PerformanceCounterSetInstance & Instance()
        {
            return *instance_;
        }
    };

    INITIALIZE_COUNTER_SET(TestCounterSet1)

    class PerformanceCounterTest
    {
    };

    namespace PerformanceCounterTestSuite
    {
    struct Cases : PerformanceCounterTest
    {
        void TestPerformanceCounterData();
        void TestPerformanceProviderCollection();
        void TestPerformanceCounterSet();
        void TestPerformanceCounterSetInstance();
        void TestPerformanceCounterDefinition();
        void TestPerformanceCounterSetDefinition();
        void TestPerformanceProviderDefinition();
        void TestPerformanceCounterMacros();
    };

    void Cases::TestPerformanceCounterData()
    {
        PerformanceCounterData data = { 0 };

        data.Increment();

        expect(1 == data.Value) << fatal;
        expect(data.Value == data.RawValue) << fatal;

        data.IncrementBy(8999);

        expect(9000 == data.Value) << fatal;
        expect(data.Value == data.RawValue) << fatal;

        data.Decrement();

        expect(8999 == data.Value) << fatal;
        expect(data.Value == data.RawValue) << fatal;

        constexpr auto largeValue = PerformanceCounterValue{0xFF} << 32;
        data.Value = largeValue;
        
        expect(largeValue == data.Value) << fatal;
        expect(data.Value == data.RawValue) << fatal;

        data.Increment();

        expect(largeValue + 1 == data.Value) << fatal;
        expect(data.Value == data.RawValue) << fatal;
    }

    void Cases::TestPerformanceProviderCollection()
    {
        Guid id1 = Guid::NewGuid();
        Guid id2 = Guid::NewGuid();

        // initial lookup, creates provider
        auto sptr1 = PerformanceProviderCollection::GetOrCreateProvider(id1);
        expect(sptr1 != nullptr) << fatal;
        expect(sptr1->Handle() != nullptr) << fatal;
        auto wptr1 = std::weak_ptr<PerformanceProvider>(sptr1);

        auto sptr2 = PerformanceProviderCollection::GetOrCreateProvider(id2);
        expect(sptr2 != nullptr) << fatal;
        expect(sptr2->Handle() != nullptr) << fatal;
        auto wptr2 = std::weak_ptr<PerformanceProvider>(sptr2);

        // providers should be different
        expect(sptr1 != sptr2) << fatal;
        expect(sptr1->Handle() != sptr2->Handle()) << fatal;

        // release of existing provider should destroy instance
        sptr1.reset();

        expect(wptr1.expired()) << fatal;
        expect(!(wptr2.expired())) << fatal;

        // GetOrCreateProvider should recreate instance
        sptr1 = PerformanceProviderCollection::GetOrCreateProvider(id1);
        expect(sptr1 != nullptr) << fatal;

        // lookup of existing providers should always return the same
        auto sptr11 = PerformanceProviderCollection::GetOrCreateProvider(id1);
        auto sptr12 = PerformanceProviderCollection::GetOrCreateProvider(id1);
        auto sptr13 = PerformanceProviderCollection::GetOrCreateProvider(id1);

        expect(sptr1 == sptr11) << fatal;
        expect(sptr11 == sptr12) << fatal;
        expect(sptr13 == sptr13) << fatal;
        
        auto sptr21 = PerformanceProviderCollection::GetOrCreateProvider(id2);
        auto sptr22 = PerformanceProviderCollection::GetOrCreateProvider(id2);
        auto sptr23 = PerformanceProviderCollection::GetOrCreateProvider(id2);

        expect(sptr2 == sptr21) << fatal;
        expect(sptr21 == sptr22) << fatal;
        expect(sptr23 == sptr23) << fatal;
    }

    void Cases::TestPerformanceCounterSet()
    {
        Guid providerId = Guid::NewGuid();
        Guid counterSetId = Guid::NewGuid();

        // create counter set
        auto counterSet = std::make_shared<PerformanceCounterSet>(providerId, counterSetId, PerformanceCounterSetInstanceType::Multiple);

        expect(counterSetId == counterSet->CounterSetId) << fatal;

        // check the counterset create the provider
        auto provider = PerformanceProviderCollection::GetOrCreateProvider(providerId);
        auto providerWeak = std::weak_ptr<PerformanceProvider>(provider);

        expect(provider->Handle() == counterSet->ProviderHandle) << fatal;

        // check that counterset holds reference to provider
        provider.reset();
        expect(!(providerWeak.expired())) << fatal;

        // check that counters are registered correctly
        std::vector<PerformanceCounterType::Enum> types;
        types.push_back(PerformanceCounterType::QueueLength);
        types.push_back(PerformanceCounterType::LargeQueueLength);
        types.push_back(PerformanceCounterType::QueueLength100Ns );
        types.push_back(PerformanceCounterType::QueueLengthObjectTime);
        types.push_back(PerformanceCounterType::RawData32);
        types.push_back(PerformanceCounterType::RawData64);
        types.push_back(PerformanceCounterType::RawDataHex32);
        types.push_back(PerformanceCounterType::RawDataHex64);
        types.push_back(PerformanceCounterType::RateOfCountPerSecond32);
        types.push_back(PerformanceCounterType::RateOfCountPerSecond64);
        types.push_back(PerformanceCounterType::RawFraction32);
        types.push_back(PerformanceCounterType::RawFraction64);
        types.push_back(PerformanceCounterType::RawBase32);
        types.push_back(PerformanceCounterType::RawBase64);
        types.push_back(PerformanceCounterType::SampleFraction);
        types.push_back(PerformanceCounterType::SampleCounter);
        types.push_back(PerformanceCounterType::SampleBase);
        types.push_back(PerformanceCounterType::AverageTimer32);
        types.push_back(PerformanceCounterType::AverageBase);
        types.push_back(PerformanceCounterType::AverageCount64);
        types.push_back(PerformanceCounterType::PercentageActive);
        types.push_back(PerformanceCounterType::PercentageNotActive);
        types.push_back(PerformanceCounterType::PercentageActive100Ns);
        types.push_back(PerformanceCounterType::PercentageNotActive100Ns);
        types.push_back(PerformanceCounterType::ElapsedTime);
        types.push_back(PerformanceCounterType::MultiTimerPercentageActive);
        types.push_back(PerformanceCounterType::MultiTimerPercentageNotActive);
        types.push_back(PerformanceCounterType::MultiTimerPercentageActive100Ns);
        types.push_back(PerformanceCounterType::MultiTimerPercentageNotActive100Ns);
        types.push_back(PerformanceCounterType::MultiTimerBase);
        types.push_back(PerformanceCounterType::Delta32);
        types.push_back(PerformanceCounterType::Delta64);
        types.push_back(PerformanceCounterType::ObjectSpecificTimer);
        types.push_back(PerformanceCounterType::PrecisionSystemTimer);
        types.push_back(PerformanceCounterType::PrecisionTimer100Ns);
        types.push_back(PerformanceCounterType::PrecisionObjectSpecificTimer);

        for (size_t i = 0; i < types.size(); ++i)
        {
            PerformanceCounterId id = static_cast<PerformanceCounterId>(i + 1);
            counterSet->AddCounter(id, types[i]);
        }

        auto registeredCounterTypes = counterSet->CounterTypes;

        for (size_t i = 0; i < types.size(); ++i)
        {
            PerformanceCounterId id = static_cast<PerformanceCounterId>(i + 1);
            
            auto it = registeredCounterTypes.find(id);

            expect(end(registeredCounterTypes) != it) << fatal;
            expect(types[i] == it->second) << fatal;
        }
    }

    void Cases::TestPerformanceCounterSetInstance()
    {
        Guid providerId = Guid::NewGuid();
        Guid counterSetId = Guid::NewGuid();

        // create the perf counter instance (implementation will assert if perf lib apis fail)
        auto counterSet = std::make_shared<PerformanceCounterSet>(providerId, counterSetId, PerformanceCounterSetInstanceType::Multiple);

        expect(counterSet != nullptr) << fatal;

        counterSet->AddCounter(1, PerformanceCounterType::RawData64);
        counterSet->AddCounter(2, PerformanceCounterType::AverageTimer32);
        counterSet->AddCounter(3, PerformanceCounterType::AverageBase);

        std::wstring instanceName = L"counterSetInstanceName";

        auto instance = counterSet->CreateCounterSetInstance(instanceName);

        expect(instance != nullptr) << fatal;

        // check that the underlying store is accessed by reference
        PerformanceCounterData & counter1 = instance->GetCounter(1);
        PerformanceCounterData & counter2 = instance->GetCounter(2);
        PerformanceCounterData & counter3 = instance->GetCounter(3);

        counter1.Value = 54;
        counter2.Value = 111;

        constexpr auto largeValue = (PerformanceCounterValue{0xFF} << 32) + 1;
        counter3.Value = largeValue;

        PerformanceCounterData & counterA = instance->GetCounter(1);
        PerformanceCounterData & counterB = instance->GetCounter(2);
        PerformanceCounterData & counterC = instance->GetCounter(3);

        expect(54 == counterA.Value) << fatal;
        expect(111 == counterB.Value) << fatal;
        expect(largeValue == counterC.Value) << fatal;

        expect(counter1.Value == counterA.Value) << fatal;
        expect(counter2.Value == counterB.Value) << fatal;
        expect(counter3.Value == counterC.Value) << fatal;

#if !defined(PLATFORM_UNIX)
        // verify the counter info (checks that counterset created it correctly)
        PERF_COUNTERSET_INSTANCE* instanceInfo = ::PerfQueryInstance(counterSet->ProviderHandle, &counterSetId.AsGUID(), instanceName.c_str(), 0);

        expect(instanceInfo != nullptr) << fatal;

        expect(counterSetId == Guid(instanceInfo->CounterSetGuid)) << fatal;
        expect((ULONG)0 == instanceInfo->InstanceId) << fatal;
        expect(instanceName == std::wstring((wchar_t*)((BYTE*)(instanceInfo) + instanceInfo->InstanceNameOffset))) << fatal;
#endif
    }

    void Cases::TestPerformanceCounterDefinition()
    {
        std::vector<PerformanceCounterType::Enum> types;
        types.push_back(PerformanceCounterType::QueueLength);
        types.push_back(PerformanceCounterType::LargeQueueLength);
        types.push_back(PerformanceCounterType::QueueLength100Ns );
        types.push_back(PerformanceCounterType::QueueLengthObjectTime);
        types.push_back(PerformanceCounterType::RawData32);
        types.push_back(PerformanceCounterType::RawData64);
        types.push_back(PerformanceCounterType::RawDataHex32);
        types.push_back(PerformanceCounterType::RawDataHex64);
        types.push_back(PerformanceCounterType::RateOfCountPerSecond32);
        types.push_back(PerformanceCounterType::RateOfCountPerSecond64);
        types.push_back(PerformanceCounterType::RawFraction32);
        types.push_back(PerformanceCounterType::RawFraction64);
        types.push_back(PerformanceCounterType::RawBase32);
        types.push_back(PerformanceCounterType::RawBase64);
        types.push_back(PerformanceCounterType::SampleFraction);
        types.push_back(PerformanceCounterType::SampleCounter);
        types.push_back(PerformanceCounterType::SampleBase);
        types.push_back(PerformanceCounterType::AverageTimer32);
        types.push_back(PerformanceCounterType::AverageBase);
        types.push_back(PerformanceCounterType::AverageCount64);
        types.push_back(PerformanceCounterType::PercentageActive);
        types.push_back(PerformanceCounterType::PercentageNotActive);
        types.push_back(PerformanceCounterType::PercentageActive100Ns);
        types.push_back(PerformanceCounterType::PercentageNotActive100Ns);
        types.push_back(PerformanceCounterType::ElapsedTime);
        types.push_back(PerformanceCounterType::MultiTimerPercentageActive);
        types.push_back(PerformanceCounterType::MultiTimerPercentageNotActive);
        types.push_back(PerformanceCounterType::MultiTimerPercentageActive100Ns);
        types.push_back(PerformanceCounterType::MultiTimerPercentageNotActive100Ns);
        types.push_back(PerformanceCounterType::MultiTimerBase);
        types.push_back(PerformanceCounterType::Delta32);
        types.push_back(PerformanceCounterType::Delta64);
        types.push_back(PerformanceCounterType::ObjectSpecificTimer);
        types.push_back(PerformanceCounterType::PrecisionSystemTimer);
        types.push_back(PerformanceCounterType::PrecisionTimer100Ns);
        types.push_back(PerformanceCounterType::PrecisionObjectSpecificTimer);

        PerformanceCounterId id = 0;

        std::wstring name(L"CounterName");
        std::wstring description(L"CounterDescription");

        for (auto it = begin(types); it != end(types); ++it)
        {
            PerformanceCounterDefinition definition(id, *it, name, description);

            expect(id == definition.Identifier) << fatal;
            expect(*it == definition.Type) << fatal;
            expect(name == definition.Name) << fatal;
            expect(description == definition.Description) << fatal;

            PerformanceCounterDefinition copy(definition);

            expect(id == copy.Identifier) << fatal;
            expect(*it == copy.Type) << fatal;
            expect(name == copy.Name) << fatal;
            expect(description == copy.Description) << fatal;

            PerformanceCounterDefinition moved(std::move(copy));

            expect(id == moved.Identifier) << fatal;
            expect(*it == moved.Type) << fatal;
            expect(name == moved.Name) << fatal;
            expect(description == moved.Description) << fatal;
        }
    }

    void Cases::TestPerformanceCounterSetDefinition()
    {
        std::wstring name(L"counterSetName");
        std::wstring description(L"counterSetDescription");

        std::vector<PerformanceCounterSetInstanceType::Enum> types;
        types.push_back(PerformanceCounterSetInstanceType::Single);
        types.push_back(PerformanceCounterSetInstanceType::Multiple);
        types.push_back(PerformanceCounterSetInstanceType::GlobalAggregate);
        types.push_back(PerformanceCounterSetInstanceType::GlobalAggregateWithHistory);
        types.push_back(PerformanceCounterSetInstanceType::MultipleAggregate);
        types.push_back(PerformanceCounterSetInstanceType::InstanceAggregate);

        for (size_t counterCount = 0; counterCount < 3; ++counterCount)
        {
            for (auto it = begin(types); end(types) != it; ++it)
            {
                Guid counterSetId = Guid::NewGuid();

                PerformanceCounterSetDefinition definition(counterSetId, name, description, *it);

                for (size_t i = 0; i < counterCount; ++i)
                {
                    std::wstring counterName(L"name");
                    std::wstring counterDescription(L"description");

                    PerformanceCounterDefinition counter((PerformanceCounterId)i + 1, PerformanceCounterType::RawBase64, counterName, counterDescription);

                    definition.AddCounterDefinition(std::move(counter));
                }

                expect(name == definition.Name) << fatal;
                expect(description == definition.Description) << fatal;
                expect(*it == definition.InstanceType) << fatal;
                expect(counterSetId == definition.Identifier) << fatal;
                expect(counterCount == definition.CounterDefinitions.size()) << fatal;

                PerformanceCounterSetDefinition copy(definition);

                expect(name == copy.Name) << fatal;
                expect(description == copy.Description) << fatal;
                expect(*it == copy.InstanceType) << fatal;
                expect(counterSetId == copy.Identifier) << fatal;
                expect(counterCount == copy.CounterDefinitions.size()) << fatal;

                PerformanceCounterSetDefinition moved(std::move(copy));

                expect(name == moved.Name) << fatal;
                expect(description == moved.Description) << fatal;
                expect(*it == moved.InstanceType) << fatal;
                expect(counterSetId == moved.Identifier) << fatal;
                expect(counterCount == moved.CounterDefinitions.size()) << fatal;
            }
        }
    }

    void Cases::TestPerformanceProviderDefinition()
    {
        PerformanceProviderDefinition provider;
        
        Guid counterSetId1 = Guid::NewGuid();

        PerformanceCounterSetDefinition counterSet1(
            counterSetId1, 
            counterSetId1.ToString(), 
            counterSetId1.ToString(), 
            PerformanceCounterSetInstanceType::Multiple);

        provider.AddCounterSetDefinition(counterSet1);

        auto & retrieved = provider.GetCounterSetDefinition(counterSetId1);

        expect(counterSetId1 == retrieved.Identifier) << fatal;

        Guid counterSetId2 = Guid::NewGuid();

        PerformanceCounterSetDefinition counterSet2(
            counterSetId2, 
            counterSetId2.ToString(), 
            counterSetId2.ToString(), 
            PerformanceCounterSetInstanceType::Multiple);

        provider.AddCounterSetDefinition(counterSet2);

        auto & retrieved2 = provider.GetCounterSetDefinition(counterSetId2);

        expect(counterSetId2 == retrieved2.Identifier) << fatal;
    }

    void Cases::TestPerformanceCounterMacros()
    {
        std::wstring instanceName1(L"instance1");

        auto instance1 = TestCounterSet1::CreateInstance(instanceName1);
        
        // check counter creation against underlying PerformanceCounterSetInstance
        instance1->Count.Value = 100;
        instance1->TimerBase.Value = 200;
        instance1->Timer.Value = 300;

        expect(100 == instance1->Count.Value) << fatal;
        expect(200 == instance1->TimerBase.Value) << fatal;
        expect(300 == instance1->Timer.Value) << fatal;

        auto & count = instance1->Instance().GetCounter(1);
        auto & timerBase = instance1->Instance().GetCounter(2);
        auto & timer = instance1->Instance().GetCounter(3);

        expect(100 == count.Value) << fatal;
        expect(200 == timerBase.Value) << fatal;
        expect(300 == timer.Value) << fatal;

        // check metadata
        auto & definition = PerformanceProviderDefinition::Singleton()->GetCounterSetDefinition(testCounterSet1Id);

        expect(testCounterSet1Id == definition.Identifier) << fatal;
        expect(testCounterSet1Id == Common::Guid(definition.Name)) << fatal;
        expect(testCounterSet1Id == Common::Guid(definition.Description)) << fatal;

        expect(end(definition.CounterDefinitions) != definition.CounterDefinitions.find(1)) << fatal;
        expect(end(definition.CounterDefinitions) != definition.CounterDefinitions.find(2)) << fatal;
        expect(end(definition.CounterDefinitions) != definition.CounterDefinitions.find(3)) << fatal;
        
        auto counterDef1 = definition.CounterDefinitions.find(1)->second;
        auto counterDef2 = definition.CounterDefinitions.find(2)->second;
        auto counterDef3 = definition.CounterDefinitions.find(3)->second;

        expect(PerformanceCounterType::RawBase64 == counterDef1.Type) << fatal;
        expect(std::wstring(L"counter1") == counterDef1.Name) << fatal;
        expect(std::wstring(L"counter1 description") == counterDef1.Description) << fatal;

        expect(PerformanceCounterType::AverageBase == counterDef2.Type) << fatal;
        expect(std::wstring(L"counter2") == counterDef2.Name) << fatal;
        expect(std::wstring(L"") == counterDef2.Description) << fatal;

        expect(PerformanceCounterType::AverageTimer32 == counterDef3.Type) << fatal;
        expect(std::wstring(L"counter3") == counterDef3.Name) << fatal;
        expect(std::wstring(L"counter3 description") == counterDef3.Description) << fatal;

        // check counterset
        auto & counterSet = TestCounterSet1::GetCounterSet();

        for (auto it = begin(counterSet.CounterTypes); end(counterSet.CounterTypes) != it; ++it)
        {
            auto & counterDef = definition.CounterDefinitions.find(it->first)->second;

            expect(counterDef.Type == it->second) << fatal;
        }
    }

    static const boost::ut::suite<"PerformanceCounterTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "PerformanceCounterTestSuite/TestPerformanceCounterData"_test = [] { Cases().TestPerformanceCounterData(); };
        "PerformanceCounterTestSuite/TestPerformanceProviderCollection"_test = [] { Cases().TestPerformanceProviderCollection(); };
        "PerformanceCounterTestSuite/TestPerformanceCounterSet"_test = [] { Cases().TestPerformanceCounterSet(); };
        "PerformanceCounterTestSuite/TestPerformanceCounterSetInstance"_test = [] { Cases().TestPerformanceCounterSetInstance(); };
        "PerformanceCounterTestSuite/TestPerformanceCounterDefinition"_test = [] { Cases().TestPerformanceCounterDefinition(); };
        "PerformanceCounterTestSuite/TestPerformanceCounterSetDefinition"_test = [] { Cases().TestPerformanceCounterSetDefinition(); };
        "PerformanceCounterTestSuite/TestPerformanceProviderDefinition"_test = [] { Cases().TestPerformanceProviderDefinition(); };
        "PerformanceCounterTestSuite/TestPerformanceCounterMacros"_test = [] { Cases().TestPerformanceCounterMacros(); };
    };
    }
}
