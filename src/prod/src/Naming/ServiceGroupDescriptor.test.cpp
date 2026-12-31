// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FabricSerializer.h"
#include <cstring>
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

    class ServiceGroupDescriptorTest
    {
    protected:
        ServiceGroupDescriptorTest() { expect(ClassSetup()) << fatal; }
        bool ClassSetup();
	public:
		class TestInitData;

        ServiceDescription CreateServiceDescription(std::wstring const & name, bool stateful, CServiceGroupDescription & serviceGroup, int partitionCount = 1);
        CServiceGroupDescription CreateServiceGroupDescription(std::wstring const & name, TestInitData & groupInitData, std::vector<std::wstring> & memberNames, std::vector<TestInitData> & memberInitData, bool isStateful, bool hasPersistedState);

        std::wstring placementConstraints_;
        int scaleoutCount_;
        std::vector<Reliability::ServiceLoadMetricDescription> metrics_;

        std::wstring groupName_;
        std::vector<std::wstring> memberNames_;

        class TestInitData : public Serialization::FabricSerializable
        {
		public:
            std::wstring data_;

            TestInitData() {}
            TestInitData(std::wstring const & data) : data_(data) { }

            static void Verify(TestInitData & expected, const unsigned char* actual, Common::Win32ULong actualSize)
            {
                TestInitData other;

                std::vector<std::byte> data;
                data.resize(actualSize);
                
                std::memcpy(data.data(), actual, actualSize);

                expect(FabricSerializer::Deserialize(other, data).IsSuccess()) << fatal;

                expect(expected.data_ == other.data_) << fatal;
            }

            FABRIC_FIELDS_01(data_);
        };

        TestInitData groupInitData_;
        std::vector<TestInitData> memberInitData_;
    };


    namespace ServiceGroupDescriptorTestSuite
    {
    struct Cases : ServiceGroupDescriptorTest
    {
        void TestExtractServiceGroupDescription();
        void TestExtractMemberServiceDescription();
        void TestExtractMemberServiceDescription_UnknownMember();
    };

    void Cases::TestExtractServiceGroupDescription()
    {
        auto group = CreateServiceGroupDescription(groupName_, groupInitData_, memberNames_, memberInitData_, true, true);
        auto service = CreateServiceDescription(groupName_, true, group);

        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(service, psd).IsSuccess()) << fatal;
        psd.IsServiceGroup = true;

        ServiceGroupDescriptor descriptor;
        expect(ServiceGroupDescriptor::Create(psd, descriptor).IsSuccess()) << fatal;
        ScopedHeap heap;

        auto serviceGroupDescription = heap.AddItem<FABRIC_SERVICE_GROUP_DESCRIPTION>();

        descriptor.ToPublicApi(heap, *serviceGroupDescription);

        // verify all members present
        expect(serviceGroupDescription->MemberDescriptions != nullptr) << fatal;
        expect(serviceGroupDescription->MemberCount == memberNames_.size()) << fatal;

        // verify member names and types
        expect(groupName_ + L"#" + memberNames_[0] == serviceGroupDescription->MemberDescriptions[0].ServiceName) << fatal;
        expect(memberNames_[0] == serviceGroupDescription->MemberDescriptions[0].ServiceType) << fatal;

        expect(groupName_ + L"#" + memberNames_[1] == serviceGroupDescription->MemberDescriptions[1].ServiceName) << fatal;
        expect(memberNames_[1] == serviceGroupDescription->MemberDescriptions[1].ServiceType) << fatal;

        // verify member init data
        TestInitData::Verify(
            memberInitData_[0], 
            serviceGroupDescription->MemberDescriptions[0].InitializationData, 
            serviceGroupDescription->MemberDescriptions[0].InitializationDataSize);

        TestInitData::Verify(
            memberInitData_[1], 
            serviceGroupDescription->MemberDescriptions[1].InitializationData, 
            serviceGroupDescription->MemberDescriptions[1].InitializationDataSize);

        // verify service description for service group
        expect(serviceGroupDescription->Description != nullptr) << fatal;
        expect(FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL == serviceGroupDescription->Description->Kind) << fatal;

        FABRIC_STATEFUL_SERVICE_DESCRIPTION* stateful = reinterpret_cast<FABRIC_STATEFUL_SERVICE_DESCRIPTION*>(serviceGroupDescription->Description->Value);

        expect(groupName_ == std::wstring(stateful->ServiceName)) << fatal;
        expect(!!stateful->HasPersistedState) << fatal;

        // verify service group init data
        expect(stateful->InitializationData != nullptr) << fatal;
        expect(stateful->InitializationDataSize > 0) << fatal;

        TestInitData::Verify(
            groupInitData_,
            stateful->InitializationData,
            stateful->InitializationDataSize);
    }

    void Cases::TestExtractMemberServiceDescription()
    {
        auto group = CreateServiceGroupDescription(groupName_, groupInitData_, memberNames_, memberInitData_, true, true);
        auto service = CreateServiceDescription(groupName_, true, group);

        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(service, psd).IsSuccess()) << fatal;
        psd.IsServiceGroup = true;

        ServiceGroupDescriptor descriptor;
        expect(ServiceGroupDescriptor::Create(psd, descriptor).IsSuccess()) << fatal;

        for (unsigned int i = 0; i < memberNames_.size(); i++)
        {
            PartitionedServiceDescriptor member;

            NamingUri memberName;
            expect(NamingUri::TryParse(groupName_ + L"#" + memberNames_[i], memberName)) << fatal;

            auto error = descriptor.GetServiceDescriptorForMember(memberName, member);

            expect(error.IsSuccess()) << fatal;

            ScopedHeap heap;

            auto memberDescription = heap.AddItem<FABRIC_SERVICE_DESCRIPTION>();

            member.ToPublicApi(heap, *memberDescription);

            // verify service description for member service
            expect(memberDescription->Value != nullptr) << fatal;
            expect(FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL == memberDescription->Kind) << fatal;

            FABRIC_STATEFUL_SERVICE_DESCRIPTION* stateful = reinterpret_cast<FABRIC_STATEFUL_SERVICE_DESCRIPTION*>(memberDescription->Value);

            expect(groupName_ + L"#" + memberNames_[i] == std::wstring(stateful->ServiceName)) << fatal;
            expect(memberNames_[i] == std::wstring(stateful->ServiceTypeName)) << fatal;
            expect(!!stateful->HasPersistedState) << fatal;

            // verify member service init data
            expect(stateful->InitializationData != nullptr) << fatal;
            expect(stateful->InitializationDataSize > 0) << fatal;

            TestInitData::Verify(
                memberInitData_[i],
                stateful->InitializationData,
                stateful->InitializationDataSize);
        }
    }

    void Cases::TestExtractMemberServiceDescription_UnknownMember()
    {
        auto group = CreateServiceGroupDescription(groupName_, groupInitData_, memberNames_, memberInitData_, true, true);
        auto service = CreateServiceDescription(groupName_, true, group);

        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(service, psd).IsSuccess()) << fatal;
        psd.IsServiceGroup = true;

        ServiceGroupDescriptor descriptor;
        expect(ServiceGroupDescriptor::Create(psd, descriptor).IsSuccess()) << fatal;

        PartitionedServiceDescriptor member;

        NamingUri memberName;
        expect(NamingUri::TryParse(L"fabric:/group#bloodynine", memberName)) << fatal;

        auto error = descriptor.GetServiceDescriptorForMember(memberName, member);

        expect(error.IsError(ErrorCodeValue::NameNotFound)) << fatal;
    }

    static const boost::ut::suite<"ServiceGroupDescriptorTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "ServiceGroupDescriptorTestSuite/TestExtractServiceGroupDescription"_test = [] { Cases().TestExtractServiceGroupDescription(); };
        "ServiceGroupDescriptorTestSuite/TestExtractMemberServiceDescription"_test = [] { Cases().TestExtractMemberServiceDescription(); };
        "ServiceGroupDescriptorTestSuite/TestExtractMemberServiceDescription_UnknownMember"_test = [] { Cases().TestExtractMemberServiceDescription_UnknownMember(); };
    };
    }

    bool ServiceGroupDescriptorTest::ClassSetup()
    {
        placementConstraints_ = L"";
        scaleoutCount_ = 0;
        metrics_ = std::vector<Reliability::ServiceLoadMetricDescription>();

        groupInitData_ = std::wstring(L"GroupInitData");

        memberNames_.push_back(L"A");
        memberNames_.push_back(L"B");

        memberInitData_.push_back(TestInitData(L"A"));
        memberInitData_.push_back(TestInitData(L"B"));

        groupName_ = std::wstring(L"fabric:/group");

        return true;
    }



    CServiceGroupDescription ServiceGroupDescriptorTest::CreateServiceGroupDescription(std::wstring const & name, TestInitData & groupInitData, std::vector<std::wstring> & memberNames, std::vector<TestInitData> & memberInitData, bool isStateful, bool hasPersistedSate)
    {
        CServiceGroupDescription description;

        description.HasPersistedState = isStateful && hasPersistedSate;

        expect(FabricSerializer::Serialize(&groupInitData, description.ServiceGroupInitializationData).IsSuccess()) << fatal;

        auto nameIter = std::begin(memberNames);
        auto dataIter = std::begin(memberInitData);

        for (; nameIter != std::end(memberNames) && dataIter != std::end(memberInitData); ++nameIter, ++dataIter)
        {
            CServiceGroupMemberDescription member;

            member.ServiceName = name + L"#" + *nameIter;
            member.ServiceType = ServiceModel::ServiceTypeIdentifier(ServiceModel::ServicePackageIdentifier(), *nameIter).ToString();
            member.ServiceDescriptionType = isStateful ? FABRIC_SERVICE_DESCRIPTION_KIND_STATEFUL : FABRIC_SERVICE_DESCRIPTION_KIND_STATELESS;
            member.Identifier = Common::Guid::NewGuid().AsGUID();

            expect(FabricSerializer::Serialize(&(*dataIter), member.ServiceGroupMemberInitializationData).IsSuccess()) << fatal;

            description.ServiceGroupMemberData.push_back(member);
        }

        return description;
    }

    ServiceDescription ServiceGroupDescriptorTest::CreateServiceDescription(std::wstring const & name, bool stateful, CServiceGroupDescription & serviceGroup, int partitionCount)
    {
        std::vector<std::byte> initData;

        expect(FabricSerializer::Serialize(&serviceGroup, initData).IsSuccess()) << fatal;

        return ServiceDescription(
            name,
            0,
            0,
            partitionCount, // partition count
            1,  // replica count 
            1,  // min write
            stateful,  // is stateful
            stateful && serviceGroup.HasPersistedState,  // has persisted
            TimeSpan::FromSeconds(300.0), //replica restart wait duration
            TimeSpan::MaxValue, // quorum loss wait duration
            TimeSpan::FromSeconds(3600.0), // stand by replica keep duration
            ServiceModel::ServiceTypeIdentifier(ServiceModel::ServicePackageIdentifier(), L"ServiceGroupType"), 
            std::vector<Reliability::ServiceCorrelationDescription>(),
            L"",    // placement constraints
            0, 
            std::vector<Reliability::ServiceLoadMetricDescription>(),
            0,
            initData);
    }

}
 

