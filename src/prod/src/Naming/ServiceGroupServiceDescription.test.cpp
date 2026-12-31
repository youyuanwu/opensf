// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FabricSerializer.h"
#include "ServiceModel/naming/NamingTypes.h"
#include "ServiceModel/ServiceGroup.Serialization.h"
#include "ServiceModel/ServiceGroup/Utility.h"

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

    class ServiceGroupServiceDescriptionTest
    {
    protected:
        ServiceGroupServiceDescriptionTest() { expect(ClassSetup()) << fatal; }
        bool ClassSetup();

    };


    namespace ServiceGroupServiceDescriptionTestSuite
    {
    struct Cases : ServiceGroupServiceDescriptionTest
    {
        void TestCreateDescription();
        void TestCreateDescriptionWithInitData();
        void TestCreateDescriptionAggregateLoadMetrics();
        void TestCreateDescriptionAggregatesDontOverride();
    };

    void Cases::TestCreateDescription()
    {
        FABRIC_SERVICE_GROUP_DESCRIPTION groupDescription = { 0 };
        
        FABRIC_SERVICE_DESCRIPTION groupServiceDescription;
        FABRIC_STATEFUL_SERVICE_DESCRIPTION groupServiceDescriptionStateful = { 0 };

        FABRIC_SERVICE_GROUP_MEMBER_DESCRIPTION members[2];

        groupDescription.Description = &groupServiceDescription;
        groupDescription.MemberDescriptions = members;
        groupDescription.MemberCount = 2;

        groupServiceDescription.Kind = FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL;
        groupServiceDescription.Value = &groupServiceDescriptionStateful;

        groupServiceDescriptionStateful.ApplicationName = L"fabric:/application";
        
        groupServiceDescriptionStateful.ServiceTypeName = L"SGType";
        groupServiceDescriptionStateful.ServiceName = L"fabric:/application/servicegroup";

        members[0].ServiceName = L"fabric:/application/servicegroup#a";
        members[0].ServiceType = L"AType";
        members[0].InitializationData = NULL;
        members[0].InitializationDataSize = 0;
        members[0].Metrics = NULL;
        members[0].MetricCount = 0;
        members[0].Reserved = NULL;

        members[1].ServiceName = L"fabric:/application/servicegroup#b";
        members[1].ServiceType = L"BType";
        members[1].InitializationData = NULL;
        members[1].InitializationDataSize = 0;
        members[1].Metrics = NULL;
        members[1].MetricCount = 0;
        members[1].Reserved = NULL;

        ServiceGroupServiceDescription description;
        description.FromServiceGroupDescription(groupDescription);

        auto serviceDescription = description.GetRawPointer();

        expect(serviceDescription != NULL) << fatal;
        expect(FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL == serviceDescription->Kind) << fatal;
        expect(serviceDescription->Value != NULL) << fatal;

        auto serviceDescriptionStateful = static_cast<FABRIC_STATEFUL_SERVICE_DESCRIPTION*>(serviceDescription->Value);

        expect(groupServiceDescriptionStateful.ServiceName == serviceDescriptionStateful->ServiceName) << fatal;
        expect(groupServiceDescriptionStateful.ServiceTypeName == serviceDescriptionStateful->ServiceTypeName) << fatal;
        expect(groupServiceDescriptionStateful.ApplicationName == serviceDescriptionStateful->ApplicationName) << fatal;

        expect(serviceDescriptionStateful->InitializationDataSize != 0) << fatal;
        expect(serviceDescriptionStateful->InitializationData != NULL) << fatal;

        CServiceGroupDescription serviceGroupDescription;

        expect(FabricSerializer::Deserialize(
            serviceGroupDescription, 
            serviceDescriptionStateful->InitializationDataSize, 
            serviceDescriptionStateful->InitializationData).IsSuccess()) << fatal;
        
        expect(static_cast<std::size_t>(2) == serviceGroupDescription.ServiceGroupMemberData.size()) << fatal;

        auto memberDescriptions = serviceGroupDescription.ServiceGroupMemberData;

        expect(std::wstring(members[0].ServiceName) == memberDescriptions[0].ServiceName) << fatal;
        expect(std::wstring(members[0].ServiceType) == memberDescriptions[0].ServiceType) << fatal;

        expect(std::wstring(members[1].ServiceName) == memberDescriptions[1].ServiceName) << fatal;
        expect(std::wstring(members[1].ServiceType) == memberDescriptions[1].ServiceType) << fatal;

        expect(static_cast<std::size_t>(0) == memberDescriptions[0].ServiceGroupMemberInitializationData.size()) << fatal;
        expect(static_cast<std::size_t>(0) == memberDescriptions[1].ServiceGroupMemberInitializationData.size()) << fatal;

        expect(0ul == serviceDescriptionStateful->MetricCount) << fatal;
        expect(NULL == serviceDescriptionStateful->Metrics) << fatal;
    }

    void Cases::TestCreateDescriptionWithInitData()
    {
        FABRIC_SERVICE_GROUP_DESCRIPTION groupDescription = { 0 };
        
        FABRIC_SERVICE_DESCRIPTION groupServiceDescription;
        FABRIC_STATEFUL_SERVICE_DESCRIPTION groupServiceDescriptionStateful = { 0 };

        FABRIC_SERVICE_GROUP_MEMBER_DESCRIPTION members[2];

        groupDescription.Description = &groupServiceDescription;
        groupDescription.MemberDescriptions = members;
        groupDescription.MemberCount = 2;

        groupServiceDescription.Kind = FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL;
        groupServiceDescription.Value = &groupServiceDescriptionStateful;

        groupServiceDescriptionStateful.ApplicationName = L"fabric:/application";
        
        groupServiceDescriptionStateful.ServiceTypeName = L"SGType";
        groupServiceDescriptionStateful.ServiceName = L"fabric:/application/servicegroup";

        std::vector<std::byte> serviceInitData;
        serviceInitData.resize(47);
        for (std::size_t i = 0; i < serviceInitData.size(); ++i)
        {
            serviceInitData[i] = (std::byte)i;
        }

        groupServiceDescriptionStateful.InitializationDataSize = static_cast<Common::Win32ULong>(serviceInitData.size());
        groupServiceDescriptionStateful.InitializationData = reinterpret_cast<unsigned char *>(serviceInitData.data());

        members[0].ServiceName = L"fabric:/application/servicegroup#a";
        members[0].ServiceType = L"AType";
        members[0].InitializationData = NULL;
        members[0].InitializationDataSize = 0;
        members[0].Metrics = NULL;
        members[0].MetricCount = 0;
        members[0].Reserved = 0;

        std::vector<std::byte> memberInitData;
        memberInitData.resize(10);
        for (std::size_t i = 0; i < memberInitData.size(); ++i)
        {
            memberInitData[i] = (std::byte)i;
        }

        members[1].ServiceName = L"fabric:/application/servicegroup#b";
        members[1].ServiceType = L"BType";
        members[1].InitializationData = reinterpret_cast<unsigned char *>(memberInitData.data());
        members[1].InitializationDataSize = static_cast<Common::Win32ULong>(memberInitData.size());
        members[1].Metrics = NULL;
        members[1].MetricCount = 0;
        members[1].Reserved = 0;

        ServiceGroupServiceDescription description;
        description.FromServiceGroupDescription(groupDescription);

        auto serviceDescription = description.GetRawPointer();

        expect(serviceDescription != NULL) << fatal;
        expect(FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL == serviceDescription->Kind) << fatal;
        expect(serviceDescription->Value != NULL) << fatal;

        auto serviceDescriptionStateful = static_cast<FABRIC_STATEFUL_SERVICE_DESCRIPTION*>(serviceDescription->Value);

        expect(groupServiceDescriptionStateful.ServiceName == serviceDescriptionStateful->ServiceName) << fatal;
        expect(groupServiceDescriptionStateful.ServiceTypeName == serviceDescriptionStateful->ServiceTypeName) << fatal;
        expect(groupServiceDescriptionStateful.ApplicationName == serviceDescriptionStateful->ApplicationName) << fatal;

        expect(serviceDescriptionStateful->InitializationDataSize != 0) << fatal;
        expect(serviceDescriptionStateful->InitializationData != NULL) << fatal;

        CServiceGroupDescription serviceGroupDescription;

        expect(FabricSerializer::Deserialize(
            serviceGroupDescription, 
            serviceDescriptionStateful->InitializationDataSize, 
            serviceDescriptionStateful->InitializationData).IsSuccess()) << fatal;
        
        expect(serviceInitData.size() == serviceGroupDescription.ServiceGroupInitializationData.size()) << fatal;
        for (std::size_t i = 0; i < serviceGroupDescription.ServiceGroupInitializationData.size(); ++i)
        {
            expect((std::byte)i == serviceGroupDescription.ServiceGroupInitializationData[i]) << fatal;
        }

        expect(static_cast<std::size_t>(2) == serviceGroupDescription.ServiceGroupMemberData.size()) << fatal;

        auto memberDescriptions = serviceGroupDescription.ServiceGroupMemberData;

        expect(static_cast<std::size_t>(0) == memberDescriptions[0].ServiceGroupMemberInitializationData.size()) << fatal;
        expect(memberInitData.size() == memberDescriptions[1].ServiceGroupMemberInitializationData.size()) << fatal;
        for (std::size_t i = 0; i < memberDescriptions[1].ServiceGroupMemberInitializationData.size(); ++i)
        {
            expect((std::byte)i == memberDescriptions[1].ServiceGroupMemberInitializationData[i]) << fatal;
        }
    }

    void Cases::TestCreateDescriptionAggregateLoadMetrics()
    {
        FABRIC_SERVICE_GROUP_DESCRIPTION groupDescription = { 0 };
        
        FABRIC_SERVICE_DESCRIPTION groupServiceDescription;
        FABRIC_STATEFUL_SERVICE_DESCRIPTION groupServiceDescriptionStateful = { 0 };

        FABRIC_SERVICE_GROUP_MEMBER_DESCRIPTION members[2];

        groupDescription.Description = &groupServiceDescription;
        groupDescription.MemberDescriptions = members;
        groupDescription.MemberCount = 2;

        groupServiceDescription.Kind = FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL;
        groupServiceDescription.Value = &groupServiceDescriptionStateful;

        groupServiceDescriptionStateful.ApplicationName = L"fabric:/application";
        
        groupServiceDescriptionStateful.ServiceTypeName = L"SGType";
        groupServiceDescriptionStateful.ServiceName = L"fabric:/application/servicegroup";

        FABRIC_SERVICE_LOAD_METRIC_DESCRIPTION metricsA[3];
        FABRIC_SERVICE_LOAD_METRIC_DESCRIPTION metricsB[2];

        memset(metricsA, 0, sizeof(metricsA));
        memset(metricsB, 0, sizeof(metricsB));

        members[0].ServiceName = L"fabric:/application/servicegroup#a";
        members[0].ServiceType = L"AType";
        members[0].InitializationData = NULL;
        members[0].InitializationDataSize = 0;
        members[0].Metrics = metricsA;
        members[0].MetricCount = 3;
        members[0].Reserved = NULL;

        members[1].ServiceName = L"fabric:/application/servicegroup#b";
        members[1].ServiceType = L"BType";
        members[1].InitializationData = NULL;
        members[1].InitializationDataSize = 0;
        members[1].Metrics = metricsB;
        members[1].MetricCount = 2;
        members[1].Reserved = NULL;

        metricsA[0].Weight = FABRIC_SERVICE_LOAD_METRIC_WEIGHT_LOW;
        metricsA[0].Name = L"M1";
        metricsA[0].PrimaryDefaultLoad = 15;
        metricsA[0].SecondaryDefaultLoad = 14;

        metricsA[1].Weight = FABRIC_SERVICE_LOAD_METRIC_WEIGHT_MEDIUM;
        metricsA[1].Name = L"M2";
        metricsA[1].PrimaryDefaultLoad = 48;
        metricsA[1].SecondaryDefaultLoad = 47;

        metricsA[2].Weight = FABRIC_SERVICE_LOAD_METRIC_WEIGHT_HIGH;
        metricsA[2].Name = L"M3";
        metricsA[2].PrimaryDefaultLoad = 4444;
        metricsA[2].SecondaryDefaultLoad = 4443;

        metricsB[0].Weight = FABRIC_SERVICE_LOAD_METRIC_WEIGHT_HIGH;
        metricsB[0].Name = L"M1";
        metricsB[0].PrimaryDefaultLoad = 100;
        metricsB[0].SecondaryDefaultLoad = 99;

        metricsB[1].Weight = FABRIC_SERVICE_LOAD_METRIC_WEIGHT_LOW;
        metricsB[1].Name = L"M2";
        metricsB[1].PrimaryDefaultLoad = 100;
        metricsB[1].SecondaryDefaultLoad = 99;

        ServiceGroupServiceDescription description;

        auto hr = description.FromServiceGroupDescription(groupDescription);
        expect(hr >= 0) << fatal;

        auto serviceDescription = description.GetRawPointer();

        expect(serviceDescription != NULL) << fatal;
        expect(FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL == serviceDescription->Kind) << fatal;
        expect(serviceDescription->Value != NULL) << fatal;

        auto serviceDescriptionStateful = static_cast<FABRIC_STATEFUL_SERVICE_DESCRIPTION*>(serviceDescription->Value);

        expect(3ul == serviceDescriptionStateful->MetricCount) << fatal;
        expect(NULL != serviceDescriptionStateful->Metrics) << fatal;

        std::map<std::wstring, FABRIC_SERVICE_LOAD_METRIC_DESCRIPTION> metrics;
        for (Common::Win32ULong i = 0; i < serviceDescriptionStateful->MetricCount; ++i)
        {
            metrics[std::wstring(serviceDescriptionStateful->Metrics[i].Name)] = serviceDescriptionStateful->Metrics[i];
        }

        expect(static_cast<std::size_t>(3) == metrics.size()) << fatal;

        expect(metrics.find(L"M1") != std::end(metrics)) << fatal;
        expect(metrics.find(L"M2") != std::end(metrics)) << fatal;
        expect(metrics.find(L"M3") != std::end(metrics)) << fatal;

        expect(100u + 15u == metrics[L"M1"].PrimaryDefaultLoad) << fatal;
        expect(99u + 14u == metrics[L"M1"].SecondaryDefaultLoad) << fatal;
        expect(FABRIC_SERVICE_LOAD_METRIC_WEIGHT_HIGH == metrics[L"M1"].Weight) << fatal;
        
        expect(100u + 48u == metrics[L"M2"].PrimaryDefaultLoad) << fatal;
        expect(99u + 47u == metrics[L"M2"].SecondaryDefaultLoad) << fatal;
        expect(FABRIC_SERVICE_LOAD_METRIC_WEIGHT_MEDIUM == metrics[L"M2"].Weight) << fatal;
        
        expect(4444u == metrics[L"M3"].PrimaryDefaultLoad) << fatal;
        expect(4443u == metrics[L"M3"].SecondaryDefaultLoad) << fatal;
        expect(FABRIC_SERVICE_LOAD_METRIC_WEIGHT_HIGH == metrics[L"M3"].Weight) << fatal;
    }

    void Cases::TestCreateDescriptionAggregatesDontOverride()
    {
        FABRIC_SERVICE_GROUP_DESCRIPTION groupDescription = { 0 };
        
        FABRIC_SERVICE_DESCRIPTION groupServiceDescription;
        FABRIC_STATEFUL_SERVICE_DESCRIPTION groupServiceDescriptionStateful = { 0 };

        FABRIC_SERVICE_GROUP_MEMBER_DESCRIPTION members[2];

        groupDescription.Description = &groupServiceDescription;
        groupDescription.MemberDescriptions = members;
        groupDescription.MemberCount = 2;

        groupServiceDescription.Kind = FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL;
        groupServiceDescription.Value = &groupServiceDescriptionStateful;

        groupServiceDescriptionStateful.ApplicationName = L"fabric:/application";
        
        groupServiceDescriptionStateful.ServiceTypeName = L"SGType";
        groupServiceDescriptionStateful.ServiceName = L"fabric:/application/servicegroup";

        FABRIC_SERVICE_LOAD_METRIC_DESCRIPTION metricsGroup[1];
        FABRIC_SERVICE_LOAD_METRIC_DESCRIPTION metricsA[3];
        FABRIC_SERVICE_LOAD_METRIC_DESCRIPTION metricsB[2];

        memset(metricsA, 0, sizeof(metricsA));
        memset(metricsB, 0, sizeof(metricsB));

        groupServiceDescriptionStateful.Metrics = metricsGroup;
        groupServiceDescriptionStateful.MetricCount = 1;

        members[0].ServiceName = L"fabric:/application/servicegroup#a";
        members[0].ServiceType = L"AType";
        members[0].InitializationData = NULL;
        members[0].InitializationDataSize = 0;
        members[0].Metrics = metricsA;
        members[0].MetricCount = 3;
        members[0].Reserved = NULL;

        members[1].ServiceName = L"fabric:/application/servicegroup#b";
        members[1].ServiceType = L"BType";
        members[1].InitializationData = NULL;
        members[1].InitializationDataSize = 0;
        members[1].Metrics = metricsB;
        members[1].MetricCount = 2;
        members[1].Reserved = NULL;

        metricsA[0].Weight = FABRIC_SERVICE_LOAD_METRIC_WEIGHT_LOW;
        metricsA[0].Name = L"M1";
        metricsA[0].PrimaryDefaultLoad = 15;
        metricsA[0].SecondaryDefaultLoad = 14;

        metricsA[1].Weight = FABRIC_SERVICE_LOAD_METRIC_WEIGHT_MEDIUM;
        metricsA[1].Name = L"M2";
        metricsA[1].PrimaryDefaultLoad = 48;
        metricsA[1].SecondaryDefaultLoad = 47;

        metricsA[2].Weight = FABRIC_SERVICE_LOAD_METRIC_WEIGHT_HIGH;
        metricsA[2].Name = L"M3";
        metricsA[2].PrimaryDefaultLoad = 4444;
        metricsA[2].SecondaryDefaultLoad = 4443;

        metricsB[0].Weight = FABRIC_SERVICE_LOAD_METRIC_WEIGHT_HIGH;
        metricsB[0].Name = L"M1";
        metricsB[0].PrimaryDefaultLoad = 100;
        metricsB[0].SecondaryDefaultLoad = 99;

        metricsB[1].Weight = FABRIC_SERVICE_LOAD_METRIC_WEIGHT_LOW;
        metricsB[1].Name = L"M2";
        metricsB[1].PrimaryDefaultLoad = 100;
        metricsB[1].SecondaryDefaultLoad = 99;

        metricsGroup[0].Weight = FABRIC_SERVICE_LOAD_METRIC_WEIGHT_ZERO;
        metricsGroup[0].Name = L"MG";
        metricsGroup[0].PrimaryDefaultLoad = 9999;
        metricsGroup[0].SecondaryDefaultLoad = 9998;

        ServiceGroupServiceDescription description;
        description.FromServiceGroupDescription(groupDescription);

        auto serviceDescription = description.GetRawPointer();

        expect(serviceDescription != NULL) << fatal;
        expect(FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL == serviceDescription->Kind) << fatal;
        expect(serviceDescription->Value != NULL) << fatal;

        auto serviceDescriptionStateful = static_cast<FABRIC_STATEFUL_SERVICE_DESCRIPTION*>(serviceDescription->Value);

        expect(1ul == serviceDescriptionStateful->MetricCount) << fatal;
        expect(NULL != serviceDescriptionStateful->Metrics) << fatal;

        std::map<std::wstring, FABRIC_SERVICE_LOAD_METRIC_DESCRIPTION> metrics;
        for (Common::Win32ULong i = 0; i < serviceDescriptionStateful->MetricCount; ++i)
        {
            metrics[std::wstring(serviceDescriptionStateful->Metrics[i].Name)] = serviceDescriptionStateful->Metrics[i];
        }

        expect(static_cast<std::size_t>(1) == metrics.size()) << fatal;
        expect(metrics.find(L"MG") != std::end(metrics)) << fatal;

        expect(9999u == metrics[L"MG"].PrimaryDefaultLoad) << fatal;
        expect(9998u == metrics[L"MG"].SecondaryDefaultLoad) << fatal;
        expect(FABRIC_SERVICE_LOAD_METRIC_WEIGHT_ZERO == metrics[L"MG"].Weight) << fatal;
    }

    static const boost::ut::suite<"ServiceGroupServiceDescriptionTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "ServiceGroupServiceDescriptionTestSuite/TestCreateDescription"_test = [] { Cases().TestCreateDescription(); };
        "ServiceGroupServiceDescriptionTestSuite/TestCreateDescriptionWithInitData"_test = [] { Cases().TestCreateDescriptionWithInitData(); };
        "ServiceGroupServiceDescriptionTestSuite/TestCreateDescriptionAggregateLoadMetrics"_test = [] { Cases().TestCreateDescriptionAggregateLoadMetrics(); };
        "ServiceGroupServiceDescriptionTestSuite/TestCreateDescriptionAggregatesDontOverride"_test = [] { Cases().TestCreateDescriptionAggregatesDontOverride(); };
    };
    }

    bool ServiceGroupServiceDescriptionTest::ClassSetup()
    {
        return true;
    }

}
