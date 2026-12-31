// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "TestTypes.h"
#include <cstdint>
#include "ManagerTypes.h"
#include "FailoverUnitTypes.h"
#include "ApplicationTypes.h"
#include "CacheTypes.h"
#include "Federation/FederationConfig.h"
#include "FederationTypes.h"
#include "Reliability/LoadBalancing/PLBConfig.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace FailoverManagerUnitTest
{
    using namespace Common;
    using namespace Client;
    using namespace Federation;
    using namespace Reliability;
    using namespace Reliability::FailoverManagerComponent;

    class TestFMServiceLookupTable
    {
    protected:

        TestFMServiceLookupTable() { expect(MethodSetup()) << fatal; }
        bool MethodSetup();

        ~TestFMServiceLookupTable() { expect(MethodCleanup()) << fatal; }
        bool MethodCleanup();

        std::vector<ConsistencyUnitDescription> GetConsistencyUnitDescriptions(int count) const;
        LockedFailoverUnitPtr GetFailoverUnit(std::int64_t lookupVersion);

        ComponentRootSPtr root_;
        FailoverManagerSPtr fm_;
    };

    namespace TestFMServiceLookupTableSuite
    {
    struct Cases : TestFMServiceLookupTable
    {
        void TestServiceLookupTable();
        void TestBroadcast();
    };

    void Cases::TestServiceLookupTable()
    {
        auto pageSizeLimit = static_cast<std::size_t>(
            Federation::FederationConfig::GetConfig().SendQueueSizeLimit * FailoverConfig::GetConfig().MessageContentBufferRatio);

        // Test an empty ServiceLookupTable.
        std::vector<ServiceTableEntry> entriesToUpdate;
        VersionRangeCollection versionRangesToUpdate;
        std::int64_t endVersion;
        fm_->FailoverUnitCacheObj.ServiceLookupTable.GetUpdates(pageSizeLimit, fm_->Generation, std::vector<ConsistencyUnitId>(), VersionRangeCollection(0, 0), entriesToUpdate, versionRangesToUpdate, endVersion);

        expect(static_cast<std::size_t>(0) == entriesToUpdate.size()) << fatal;
        expect(versionRangesToUpdate.IsEmpty) << fatal;
        expect(1 == endVersion) << fatal;

        // Add 3 services having 5 FailoverUnits each.
        for (int i = 0; i < 3; i++)
        {
            std::wstring serviceName = L"TestService" + StringUtility::ToWString(i);
            std::wstring serviceType = L"ServiceType" + StringUtility::ToWString(i);
            ServiceModel::ServiceTypeIdentifier typeId(ServiceModel::ServicePackageIdentifier(L"TestApp_App0", L"TestPackage"), serviceType);

            std::wstring placementConstraints = L"";
            int scaleoutCount = 0;
            ServiceDescription serviceDescription = ServiceDescription(serviceName, 0, 0, 5, 3, 2, true, true, TimeSpan::FromSeconds(60.0), TimeSpan::MaxValue, TimeSpan::FromSeconds(300.0), typeId, std::vector<ServiceCorrelationDescription>(), placementConstraints, scaleoutCount, std::vector<ServiceLoadMetricDescription>(), 0, std::vector<std::byte>());
            std::vector<ConsistencyUnitDescription> consistencyUnitDescriptions = GetConsistencyUnitDescriptions(5);

            ErrorCode error = fm_->ServiceCacheObj.CreateService(std::move(serviceDescription), std::move(consistencyUnitDescriptions), false);
            expect(error.IsSuccess()) << fatal;
        }

        entriesToUpdate.clear();
        fm_->FailoverUnitCacheObj.ServiceLookupTable.GetUpdates(pageSizeLimit, fm_->Generation, std::vector<ConsistencyUnitId>(), VersionRangeCollection(0, 0), entriesToUpdate, versionRangesToUpdate, endVersion);

        expect(static_cast<std::size_t>(15) == entriesToUpdate.size()) << fatal;
        expect(static_cast<std::size_t>(1) == versionRangesToUpdate.VersionRanges.size()) << fatal;
        expect(1 == versionRangesToUpdate.VersionRanges[0].StartVersion) << fatal;
        expect(16 == versionRangesToUpdate.VersionRanges[0].EndVersion) << fatal;
        expect(16 == fm_->FailoverUnitCacheObj.ServiceLookupTable.EndVersion) << fatal;
        expect(16 == endVersion) << fatal;

        // Update the ServiceLookupTable with an existing updated FailoverUnit.
        auto failoverUnit = GetFailoverUnit(1);
        fm_->FailoverUnitCacheObj.ServiceLookupTable.UpdateLookupVersion(*failoverUnit);
        fm_->FailoverUnitCacheObj.ServiceLookupTable.Update(*failoverUnit);

        entriesToUpdate.clear();
        fm_->FailoverUnitCacheObj.ServiceLookupTable.GetUpdates(pageSizeLimit, fm_->Generation, std::vector<ConsistencyUnitId>(), VersionRangeCollection(0, 0), entriesToUpdate, versionRangesToUpdate, endVersion);

        expect(static_cast<std::size_t>(15) == entriesToUpdate.size()) << fatal;
        expect(static_cast<std::size_t>(1) == versionRangesToUpdate.VersionRanges.size()) << fatal;
        expect(1 == versionRangesToUpdate.VersionRanges[0].StartVersion) << fatal;
        expect(17 == versionRangesToUpdate.VersionRanges[0].EndVersion) << fatal;
        expect(17 == fm_->FailoverUnitCacheObj.ServiceLookupTable.EndVersion) << fatal;
        expect(17 == endVersion) << fatal;

        // Update the ServiceLookupTable with an existing FailoverUnit that failed persistence.
        fm_->FailoverUnitCacheObj.ServiceLookupTable.UpdateLookupVersion(*failoverUnit);
        fm_->FailoverUnitCacheObj.ServiceLookupTable.OnUpdateFailed(*failoverUnit);

        entriesToUpdate.clear();
        fm_->FailoverUnitCacheObj.ServiceLookupTable.GetUpdates(pageSizeLimit, fm_->Generation, std::vector<ConsistencyUnitId>(), VersionRangeCollection(0, 0), entriesToUpdate, versionRangesToUpdate, endVersion);

        expect(static_cast<std::size_t>(15) == entriesToUpdate.size()) << fatal;
        expect(static_cast<std::size_t>(1) == versionRangesToUpdate.VersionRanges.size()) << fatal;
        expect(1 == versionRangesToUpdate.VersionRanges[0].StartVersion) << fatal;
        expect(18 == versionRangesToUpdate.VersionRanges[0].EndVersion) << fatal;
        expect(18 == fm_->FailoverUnitCacheObj.ServiceLookupTable.EndVersion) << fatal;
        expect(18 == endVersion) << fatal;

        // Update the ServiceLookupTable with an existing FailoverUnit that failed persistence previously.
        fm_->FailoverUnitCacheObj.ServiceLookupTable.UpdateLookupVersion(*failoverUnit);
        fm_->FailoverUnitCacheObj.ServiceLookupTable.Update(*failoverUnit);

        entriesToUpdate.clear();
        fm_->FailoverUnitCacheObj.ServiceLookupTable.GetUpdates(pageSizeLimit, fm_->Generation, std::vector<ConsistencyUnitId>(), VersionRangeCollection(0, 0), entriesToUpdate, versionRangesToUpdate, endVersion);

        expect(static_cast<std::size_t>(15) == entriesToUpdate.size()) << fatal;
        expect(static_cast<std::size_t>(1) == versionRangesToUpdate.VersionRanges.size()) << fatal;
        expect(1 == versionRangesToUpdate.VersionRanges[0].StartVersion) << fatal;
        expect(19 == versionRangesToUpdate.VersionRanges[0].EndVersion) << fatal;
        expect(19 == fm_->FailoverUnitCacheObj.ServiceLookupTable.EndVersion) << fatal;
        expect(19 == endVersion) << fatal;

        // Three FailoverUnits getting updated simulteneously.
        auto failoverUnit1 = GetFailoverUnit(2);
        auto failoverUnit2 = GetFailoverUnit(3);
        auto failoverUnit3 = GetFailoverUnit(4);
        fm_->FailoverUnitCacheObj.ServiceLookupTable.UpdateLookupVersion(*failoverUnit1);
        fm_->FailoverUnitCacheObj.ServiceLookupTable.UpdateLookupVersion(*failoverUnit2);
        fm_->FailoverUnitCacheObj.ServiceLookupTable.UpdateLookupVersion(*failoverUnit3);
        fm_->FailoverUnitCacheObj.ServiceLookupTable.OnUpdateFailed(*failoverUnit1);
        fm_->FailoverUnitCacheObj.ServiceLookupTable.Update(*failoverUnit3);
        fm_->FailoverUnitCacheObj.ServiceLookupTable.Update(*failoverUnit2);

        entriesToUpdate.clear();
        fm_->FailoverUnitCacheObj.ServiceLookupTable.GetUpdates(pageSizeLimit, fm_->Generation, std::vector<ConsistencyUnitId>(), VersionRangeCollection(0, 0), entriesToUpdate, versionRangesToUpdate, endVersion);

        expect(static_cast<std::size_t>(15) == entriesToUpdate.size()) << fatal;
        expect(static_cast<std::size_t>(1) == versionRangesToUpdate.VersionRanges.size()) << fatal;
        expect(1 == versionRangesToUpdate.VersionRanges[0].StartVersion) << fatal;
        expect(22 == versionRangesToUpdate.VersionRanges[0].EndVersion) << fatal;
        expect(22 == fm_->FailoverUnitCacheObj.ServiceLookupTable.EndVersion) << fatal;
        expect(22 == endVersion) << fatal;

        // Client has partial data
        entriesToUpdate.clear();
        fm_->FailoverUnitCacheObj.ServiceLookupTable.GetUpdates(pageSizeLimit, fm_->Generation, std::vector<ConsistencyUnitId>(), VersionRangeCollection(1, 6), entriesToUpdate, versionRangesToUpdate, endVersion);

        expect(static_cast<std::size_t>(13) == entriesToUpdate.size()) << fatal; // version 2 & 5 will not be included
        expect(static_cast<std::size_t>(1) == versionRangesToUpdate.VersionRanges.size()) << fatal;
        expect(6 == versionRangesToUpdate.VersionRanges[0].StartVersion) << fatal;
        expect(22 == versionRangesToUpdate.VersionRanges[0].EndVersion) << fatal;

        // Test too many entries
        pageSizeLimit = 1500;
        entriesToUpdate.clear();
        fm_->FailoverUnitCacheObj.ServiceLookupTable.GetUpdates(pageSizeLimit, fm_->Generation, std::vector<ConsistencyUnitId>(), VersionRangeCollection(1, 6), entriesToUpdate, versionRangesToUpdate, endVersion);

        expect(static_cast<std::size_t>(12) == entriesToUpdate.size()) << fatal; // version 2 & 5 will not be included
        expect(static_cast<std::size_t>(1) == versionRangesToUpdate.VersionRanges.size()) << fatal;
        expect(6 == versionRangesToUpdate.VersionRanges[0].StartVersion) << fatal;
        expect(21 == versionRangesToUpdate.VersionRanges[0].EndVersion) << fatal;
        expect(21 == endVersion) << fatal;

        pageSizeLimit = 700;
        entriesToUpdate.clear();
        fm_->FailoverUnitCacheObj.ServiceLookupTable.GetUpdates(pageSizeLimit, fm_->Generation, std::vector<ConsistencyUnitId>(), VersionRangeCollection(1, 6), entriesToUpdate, versionRangesToUpdate, endVersion);

        expect(static_cast<std::size_t>(5) == entriesToUpdate.size()) << fatal; // version 2 & 5 will not be included
        expect(static_cast<std::size_t>(1) == versionRangesToUpdate.VersionRanges.size()) << fatal;
        expect(6 == versionRangesToUpdate.VersionRanges[0].StartVersion) << fatal;
        expect(11 == versionRangesToUpdate.VersionRanges[0].EndVersion) << fatal;
        expect(11 == endVersion) << fatal;

        pageSizeLimit = 1024 * 1024;

        // Update the ServiceLookupTable with an existing FailoverUnit that failed persistence previously.
        fm_->FailoverUnitCacheObj.ServiceLookupTable.UpdateLookupVersion(*failoverUnit1);
        fm_->FailoverUnitCacheObj.ServiceLookupTable.Update(*failoverUnit1);

        entriesToUpdate.clear();
        fm_->FailoverUnitCacheObj.ServiceLookupTable.GetUpdates(pageSizeLimit, fm_->Generation, std::vector<ConsistencyUnitId>(), VersionRangeCollection(0, 0), entriesToUpdate, versionRangesToUpdate, endVersion);

        expect(static_cast<std::size_t>(15) == entriesToUpdate.size()) << fatal;
        expect(static_cast<std::size_t>(1) == versionRangesToUpdate.VersionRanges.size()) << fatal;
        expect(1 == versionRangesToUpdate.VersionRanges[0].StartVersion) << fatal;
        expect(23 == versionRangesToUpdate.VersionRanges[0].EndVersion) << fatal;
        expect(23 == fm_->FailoverUnitCacheObj.ServiceLookupTable.EndVersion) << fatal;
        expect(23 == endVersion) << fatal;

        // Add another service.
        std::wstring serviceName = L"TestService4";
        std::wstring serviceType = L"ServiceType4";
        ServiceModel::ServiceTypeIdentifier typeId(ServiceModel::ServicePackageIdentifier(L"TestApp_App0", L"TestPackage"), serviceType);

        std::wstring placementConstraints = L"";
        int scaleoutCount = 0;
        ServiceDescription serviceDescription = ServiceDescription(serviceName, 0, 0, 5, 3, 2, true, true, TimeSpan::FromSeconds(60.0), TimeSpan::MaxValue, TimeSpan::FromSeconds(300.0), typeId, std::vector<ServiceCorrelationDescription>(), placementConstraints, scaleoutCount, std::vector<ServiceLoadMetricDescription>(), 0, std::vector<std::byte>());
        std::vector<ConsistencyUnitDescription> consistencyUnitDescriptions = GetConsistencyUnitDescriptions(5);

        ErrorCode error = fm_->ServiceCacheObj.CreateService(std::move(serviceDescription), std::move(consistencyUnitDescriptions), false);
        expect(error.IsSuccess()) << fatal;

        entriesToUpdate.clear();
        fm_->FailoverUnitCacheObj.ServiceLookupTable.GetUpdates(pageSizeLimit, fm_->Generation, std::vector<ConsistencyUnitId>(), VersionRangeCollection(0, 0), entriesToUpdate, versionRangesToUpdate, endVersion);

        expect(static_cast<std::size_t>(20) == entriesToUpdate.size()) << fatal;
        expect(static_cast<std::size_t>(1) == versionRangesToUpdate.VersionRanges.size()) << fatal;
        expect(1 == versionRangesToUpdate.VersionRanges[0].StartVersion) << fatal;
        expect(28 == versionRangesToUpdate.VersionRanges[0].EndVersion) << fatal;
        expect(28 == fm_->FailoverUnitCacheObj.ServiceLookupTable.EndVersion) << fatal;
        expect(28 == endVersion) << fatal;

        // Resolve request includes explicit ConsistencyUnitIds when incoming generation is equal to FM generation
        std::vector<ConsistencyUnitId> consistencyUnitIds;
        for (FailoverUnitId const& failoverUnitId : fm_->ServiceCacheObj.GetService(L"TestService4")->FailoverUnitIds)
        {
            consistencyUnitIds.push_back(ConsistencyUnitId(failoverUnitId.Guid));
        }

        entriesToUpdate.clear();
        fm_->FailoverUnitCacheObj.ServiceLookupTable.GetUpdates(pageSizeLimit, fm_->Generation, consistencyUnitIds, VersionRangeCollection(0, 0), entriesToUpdate, versionRangesToUpdate, endVersion);
        
        expect(static_cast<std::size_t>(20) == entriesToUpdate.size()) << fatal;
        expect(static_cast<std::size_t>(1) == versionRangesToUpdate.VersionRanges.size()) << fatal;
        expect(1 == versionRangesToUpdate.VersionRanges[0].StartVersion) << fatal;
        expect(28 == versionRangesToUpdate.VersionRanges[0].EndVersion) << fatal;
        expect(28 == fm_->FailoverUnitCacheObj.ServiceLookupTable.EndVersion) << fatal;
        expect(28 == endVersion) << fatal;

        entriesToUpdate.clear();
        fm_->FailoverUnitCacheObj.ServiceLookupTable.GetUpdates(pageSizeLimit, fm_->Generation, consistencyUnitIds, VersionRangeCollection(1, 6), entriesToUpdate, versionRangesToUpdate, endVersion);

        expect(static_cast<std::size_t>(19) == entriesToUpdate.size()) << fatal;
        expect(static_cast<std::size_t>(1) == versionRangesToUpdate.VersionRanges.size()) << fatal;
        expect(6 == versionRangesToUpdate.VersionRanges[0].StartVersion) << fatal;
        expect(28 == versionRangesToUpdate.VersionRanges[0].EndVersion) << fatal;
        expect(28 == fm_->FailoverUnitCacheObj.ServiceLookupTable.EndVersion) << fatal;
        expect(28 == endVersion) << fatal;

        // Resolve request includes explicit ConsistencyUnitIds when incoming generation is less than FM generation
        entriesToUpdate.clear();
        fm_->FailoverUnitCacheObj.ServiceLookupTable.GetUpdates(pageSizeLimit, GenerationNumber(), consistencyUnitIds, VersionRangeCollection(0, 0), entriesToUpdate, versionRangesToUpdate, endVersion);

        expect(static_cast<std::size_t>(20) == entriesToUpdate.size()) << fatal;
        expect(static_cast<std::size_t>(1) == versionRangesToUpdate.VersionRanges.size()) << fatal;
        expect(1 == versionRangesToUpdate.VersionRanges[0].StartVersion) << fatal;
        expect(28 == versionRangesToUpdate.VersionRanges[0].EndVersion) << fatal;
        expect(28 == fm_->FailoverUnitCacheObj.ServiceLookupTable.EndVersion) << fatal;
        expect(28 == endVersion) << fatal;

        entriesToUpdate.clear();
        fm_->FailoverUnitCacheObj.ServiceLookupTable.GetUpdates(pageSizeLimit, GenerationNumber(), consistencyUnitIds, VersionRangeCollection(1, 6), entriesToUpdate, versionRangesToUpdate, endVersion);

        expect(static_cast<std::size_t>(20) == entriesToUpdate.size()) << fatal;
        expect(static_cast<std::size_t>(1) == versionRangesToUpdate.VersionRanges.size()) << fatal;
        expect(1 == versionRangesToUpdate.VersionRanges[0].StartVersion) << fatal;
        expect(28 == versionRangesToUpdate.VersionRanges[0].EndVersion) << fatal;
        expect(28 == fm_->FailoverUnitCacheObj.ServiceLookupTable.EndVersion) << fatal;
        expect(28 == endVersion) << fatal;
    }

    void Cases::TestBroadcast()
    {
        FMServiceLookupTable & lookupTable = fm_->FailoverUnitCacheObj.ServiceLookupTable;

        //
        // Initial case when ServiceLookupTable is empty
        //
        ServiceTableUpdateMessageBody body;
        bool result = lookupTable.TryGetServiceTableUpdateMessageBody(body);
        expect(!(result)) << fatal;

        // Add 3 services having 5 FailoverUnits each.
        for (int i = 0; i < 3; i++)
        {
            std::wstring serviceName = L"TestService" + StringUtility::ToWString(i);
            std::wstring serviceType = L"ServiceType" + StringUtility::ToWString(i);
            ServiceModel::ServiceTypeIdentifier typeId(ServiceModel::ServicePackageIdentifier(L"TestApp_App0", L"TestPackage"), serviceType);

            std::wstring placementConstraints = L"";
            int scaleoutCount = 0;
            ServiceDescription serviceDescription = ServiceDescription(serviceName, 0, 0, 5, 3, 2, true, true, TimeSpan::FromSeconds(60.0), TimeSpan::MaxValue, TimeSpan::FromSeconds(300.0), typeId, std::vector<ServiceCorrelationDescription>(), placementConstraints, scaleoutCount, std::vector<ServiceLoadMetricDescription>(), 0, std::vector<std::byte>());
            std::vector<ConsistencyUnitDescription> consistencyUnitDescriptions = GetConsistencyUnitDescriptions(5);

            ErrorCode error = fm_->ServiceCacheObj.CreateService(std::move(serviceDescription), std::move(consistencyUnitDescriptions), false);
            expect(error.IsSuccess()) << fatal;
        }

        //
        // First broadcast should contain all the entries
        //
        ServiceTableUpdateMessageBody body1;
        result = lookupTable.TryGetServiceTableUpdateMessageBody(body1);

        expect(result) << fatal;
        expect(body1.EndVersion == 16) << fatal;
        expect(body1.VersionRangeCollection.VersionRanges.size() == 1) << fatal;
        expect(body1.VersionRangeCollection.VersionRanges[0].StartVersion == 1) << fatal;
        expect(body1.VersionRangeCollection.VersionRanges[0].EndVersion == 16) << fatal;
        expect(body1.ServiceTableEntries.size() == 15) << fatal;

        //
        // Second broadcast should also contain all the entries becaues each update is broadcasted twice (by default)
        //
        ServiceTableUpdateMessageBody body2;
        result = lookupTable.TryGetServiceTableUpdateMessageBody(body2);

        expect(result) << fatal;
        expect(body2.EndVersion == 16) << fatal;
        expect(body2.VersionRangeCollection.VersionRanges.size() == 1) << fatal;
        expect(body2.VersionRangeCollection.VersionRanges[0].StartVersion == 1) << fatal;
        expect(body2.VersionRangeCollection.VersionRanges[0].EndVersion == 16) << fatal;
        expect(body2.ServiceTableEntries.size() == 15) << fatal;

        //
        // Third broadcast should not contain any entry
        //
        ServiceTableUpdateMessageBody body3;
        result = lookupTable.TryGetServiceTableUpdateMessageBody(body3);

        expect(result) << fatal;
        expect(body3.EndVersion == 16) << fatal;
        expect(body3.VersionRangeCollection.IsEmpty) << fatal;
        expect(body3.ServiceTableEntries.size() == 0) << fatal;

        //
        // Broadcast after a single update should only contain one entry
        //
        LockedFailoverUnitPtr failoverUnit = this->GetFailoverUnit(1);
        lookupTable.UpdateLookupVersion(*failoverUnit);
        lookupTable.Update(*failoverUnit);
        failoverUnit.Release(false, false);

        ServiceTableUpdateMessageBody body4;
        result = lookupTable.TryGetServiceTableUpdateMessageBody(body4);

        expect(result) << fatal;
        expect(body4.EndVersion == 17) << fatal;
        expect(body4.VersionRangeCollection.VersionRanges.size() == 1) << fatal;
        expect(body4.VersionRangeCollection.VersionRanges[0].StartVersion == 16) << fatal;
        expect(body4.VersionRangeCollection.VersionRanges[0].EndVersion == 17) << fatal;
        expect(body4.ServiceTableEntries.size() == 1) << fatal;

        //
        // After another update, broadcast should only contain two entries
        //
        failoverUnit = GetFailoverUnit(2);
        lookupTable.UpdateLookupVersion(*failoverUnit);
        lookupTable.Update(*failoverUnit);
        failoverUnit.Release(false, false);

        ServiceTableUpdateMessageBody body5;
        result = lookupTable.TryGetServiceTableUpdateMessageBody(body5);

        expect(result) << fatal;
        expect(body5.EndVersion == 18) << fatal;
        expect(body5.VersionRangeCollection.VersionRanges.size() == 1) << fatal;
        expect(body5.VersionRangeCollection.VersionRanges[0].StartVersion == 16) << fatal;
        expect(body5.VersionRangeCollection.VersionRanges[0].EndVersion == 18) << fatal;
        expect(body5.ServiceTableEntries.size() == 2) << fatal;

        //
        // A failed update(FT1) should not be included in the broadcast. Since the failed
        // version is at the end, it will not be included in the broadcasted version
        // ranges.
        //
        failoverUnit = GetFailoverUnit(3);
        lookupTable.UpdateLookupVersion(*failoverUnit);
        lookupTable.OnUpdateFailed(*failoverUnit);
        failoverUnit.Release(false, false);

        ServiceTableUpdateMessageBody body6;
        result = lookupTable.TryGetServiceTableUpdateMessageBody(body6);

        expect(result) << fatal;
        expect(body6.EndVersion == 19) << fatal;
        expect(body6.VersionRangeCollection.VersionRanges.size() == 1) << fatal;
        expect(body6.VersionRangeCollection.VersionRanges[0].StartVersion == 17) << fatal;
        expect(body6.VersionRangeCollection.VersionRanges[0].EndVersion == 19) << fatal;
        expect(body6.ServiceTableEntries.size() == 1) << fatal;

        //
        // A successful update(FT1) after a failure(FT2) should create a hole in version ranges.
        // Since there are no entries to be broadcasted with version less than that of
        // the hole, only a single version range will be broadcased.
        //
        failoverUnit = GetFailoverUnit(4);
        lookupTable.UpdateLookupVersion(*failoverUnit);
        lookupTable.Update(*failoverUnit);
        failoverUnit.Release(false, false);

        ServiceTableUpdateMessageBody body7;
        result = lookupTable.TryGetServiceTableUpdateMessageBody(body7);

        expect(result) << fatal;
        expect(body7.EndVersion == 20) << fatal;
        expect(body7.VersionRangeCollection.VersionRanges.size() == 1) << fatal;
        expect(body7.VersionRangeCollection.VersionRanges[0].StartVersion == 18) << fatal;
        expect(body7.VersionRangeCollection.VersionRanges[0].EndVersion == 20) << fatal;
        expect(body7.ServiceTableEntries.size() == 1) << fatal;

        //
        // A failed update(FT1) followed by a successful update(FT2) should result in a hole in
        // the broadcasted version ranges.
        //
        failoverUnit = GetFailoverUnit(5);
        lookupTable.UpdateLookupVersion(*failoverUnit);
        lookupTable.OnUpdateFailed(*failoverUnit);
        failoverUnit.Release(false, false);

        failoverUnit = GetFailoverUnit(6);
        lookupTable.UpdateLookupVersion(*failoverUnit);
        lookupTable.Update(*failoverUnit);
        failoverUnit.Release(false, false);

        ServiceTableUpdateMessageBody body8;
        result = lookupTable.TryGetServiceTableUpdateMessageBody(body8);

        expect(result) << fatal;
        expect(body8.EndVersion == 22) << fatal;
        expect(body8.VersionRangeCollection.VersionRanges.size() == 1) << fatal;
        expect(body8.VersionRangeCollection.VersionRanges[0].StartVersion == 19) << fatal;
        expect(body8.VersionRangeCollection.VersionRanges[0].EndVersion == 22) << fatal;
        expect(body8.ServiceTableEntries.size() == 2) << fatal;

        //
        // A failed update(FT1) followed by an eventual successful update(FT1) should fill
        // the hole.
        //
        failoverUnit = GetFailoverUnit(7);
        lookupTable.UpdateLookupVersion(*failoverUnit);
        lookupTable.OnUpdateFailed(*failoverUnit);
        failoverUnit.Release(false, false);

        failoverUnit = GetFailoverUnit(8);
        lookupTable.UpdateLookupVersion(*failoverUnit);
        lookupTable.Update(*failoverUnit);
        failoverUnit.Release(false, false);

        failoverUnit = GetFailoverUnit(22);
        lookupTable.UpdateLookupVersion(*failoverUnit);
        lookupTable.Update(*failoverUnit);
        failoverUnit.Release(false, false);

        ServiceTableUpdateMessageBody body9;
        result = lookupTable.TryGetServiceTableUpdateMessageBody(body9);

        expect(result) << fatal;
        expect(body9.EndVersion == 25) << fatal;
        expect(body9.VersionRangeCollection.VersionRanges.size() == 1) << fatal;
        expect(body9.VersionRangeCollection.VersionRanges[0].StartVersion == 20) << fatal;
        expect(body9.VersionRangeCollection.VersionRanges[0].EndVersion == 25) << fatal;
        expect(body9.ServiceTableEntries.size() == 3) << fatal;
    }

    static const boost::ut::suite<"TestFMServiceLookupTableSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestFMServiceLookupTableSuite/TestServiceLookupTable"_test = [] { Cases().TestServiceLookupTable(); };
        "TestFMServiceLookupTableSuite/TestBroadcast"_test = [] { Cases().TestBroadcast(); };
    };
    }

    bool TestFMServiceLookupTable::MethodSetup()
    {
        LoadBalancingComponent::PLBConfig::Test_Reset();
        auto & config_plb = Reliability::LoadBalancingComponent::PLBConfig::GetConfig();
        config_plb.IsTestMode = true;
        config_plb.DummyPLBEnabled = true;
        config_plb.PLBRefreshInterval = (TimeSpan::MaxValue); //set so that PLB won't spawn threads to balance empty data structures in functional tests
        config_plb.ProcessPendingUpdatesInterval = (TimeSpan::MaxValue);//set so that PLB won't spawn threads to balance empty data structures in functional tests

        FailoverConfig::Test_Reset();
        FailoverConfig & config = FailoverConfig::GetConfig();
        config.IsTestMode = true;
        config.DummyPLBEnabled = true;
        config.ServiceLocationBroadcastInterval = TimeSpan::MaxValue;
        config.PeriodicStateScanInterval = TimeSpan::MaxValue;

        root_ = std::make_shared<ComponentRoot>();
        fm_ = TestHelper::CreateFauxFM(*root_);

        GenerationNumber generationNumber = GenerationNumber(DateTime::Now().Ticks, fm_->Federation.Id);
        fm_->SetGeneration(generationNumber);

        return true;
    }

    bool TestFMServiceLookupTable::MethodCleanup()
    {
        fm_->Close(true /* isStoreCloseNeeded */);
        FailoverConfig::Test_Reset();

        return true;
    }

    LockedFailoverUnitPtr TestFMServiceLookupTable::GetFailoverUnit(std::int64_t lookupVersion)
    {
        auto visitor = fm_->FailoverUnitCacheObj.CreateVisitor(false, TimeSpan::Zero);
        for (;;)
        {
            auto failoverUnit = visitor->MoveNext();
            if (!failoverUnit)
            {
                break;
            }

            if (failoverUnit->LookupVersion == lookupVersion)
            {
                return failoverUnit;
            }
        }

#if !defined(PLATFORM_UNIX)
        return nullptr;
#else
        return LockedFailoverUnitPtr();
#endif
    }

    std::vector<ConsistencyUnitDescription> TestFMServiceLookupTable::GetConsistencyUnitDescriptions(int count) const
    {
        std::vector<ConsistencyUnitDescription> consistencyUnitDescriptions;
        for (int i = 0; i < count; i++)
        {
            consistencyUnitDescriptions.push_back(ConsistencyUnitDescription());
        }

        return consistencyUnitDescriptions;
    }
}
