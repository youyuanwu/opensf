// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "HealthTypes.h"

#include "Common/TextTraceComponent.h"
#include "TestHealthClient.h"

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace ReplicationUnitTest
{
    using namespace Common;
    using namespace std;
    using namespace Reliability::ReplicationComponent;

    using ReplicationTrace = TextTraceComponent<TraceTaskCodes::Replication>;

    static Common::StringLiteral const Source("TESTBatchedHealthReporter");

    ErrorCode HealthClient::ReportReplicatorHealth(
        SystemHealthReportCode::Enum reportCode,
        wstring const & dynamicProperty,
        wstring const & extraDescription,
        FABRIC_SEQUENCE_NUMBER sequenceNumber,
        TimeSpan const & timeToLive)
    {
        ++numberOfReportsSent_;
        expect(expectReports_) << "No health report expected" << fatal;
        reports_.emplace_back(reportCode, dynamicProperty, extraDescription, sequenceNumber, timeToLive);
        return ErrorCode();
    }

    class TestBatchedHealthReporter
    {
    };

    namespace TestBatchedHealthReporterSuite
    {
    struct Cases : TestBatchedHealthReporter
    {
        void TestDisabled();
        void TestOk();
        void TestSimpleWarningReport();
        void TestWarningsWithinIntervalReport();
        void TestWarningsWithinIntervalAndCloseImmediatelyReport();
        void TestWarningsAndOkWithinIntervalReport();
        void TestWarningAndOkin2IntervalsReport();
        void TestOksWithinIntervalReport();
    };

    void Cases::TestDisabled()
    {
        ReplicationEndpointId endpoint(Common::Guid::NewGuid(), 0);
        auto healthClient = HealthClient::Create(false);

        ReplicationTrace::WriteInfo(
            Source,
            "Start TestDisabled. Partition = {0}", endpoint.PartitionId);
        
        auto sender = BatchedHealthReporter::Create(
            endpoint.PartitionId,
            endpoint,
            HealthReportType::SecondaryReplicationQueueStatus,
            TimeSpan::Zero,
            healthClient);

        // Since timespan is zero, health reporting should be disalbed
        sender->ScheduleWarningReport(L"Temp");
        
        expect(false == sender->Test_IsTimerRunning) << "Timer running check" << fatal;
        expect(::FABRIC_HEALTH_STATE_OK == sender->Test_LatestHealthState) << "Latest health state check" << fatal;

        sender->Close();

        expect(0 == healthClient->NumberofReportsSent) << "Number of reports check" << fatal;
    }
 
    void Cases::TestOk()
    {
        ReplicationEndpointId endpoint(Common::Guid::NewGuid(), 0);
        auto healthClient = HealthClient::Create(true);

        ReplicationTrace::WriteInfo(
            Source,
            "Start TestOk. Partition = {0}", endpoint.PartitionId);
        
        auto sender = BatchedHealthReporter::Create(
            endpoint.PartitionId,
            endpoint,
            HealthReportType::SecondaryReplicationQueueStatus,
            TimeSpan::FromMilliseconds(1),
            healthClient);

        sender->ScheduleOKReport();
        expect(false == sender->Test_IsTimerRunning) << "Timer running check" << fatal;

        sender->Close();

        expect(::FABRIC_HEALTH_STATE_OK == sender->Test_LatestHealthState) << "Latest health state check" << fatal;
        expect(0 == healthClient->NumberofReportsSent) << "Number of reports check" << fatal;
    }

    void Cases::TestSimpleWarningReport()
    {
        ReplicationEndpointId endpoint(Common::Guid::NewGuid(), 0);
        auto healthClient = HealthClient::Create(true);

        ReplicationTrace::WriteInfo(
            Source,
            "Start TestSimpleWarningReport. Partition = {0}", endpoint.PartitionId);
        
        auto sender = BatchedHealthReporter::Create(
            endpoint.PartitionId,
            endpoint,
            HealthReportType::SecondaryReplicationQueueStatus,
            TimeSpan::FromMilliseconds(50),
            healthClient);

        sender->ScheduleWarningReport(L"Temp");
        expect(true == sender->Test_IsTimerRunning) << "Timer running check" << fatal;
        std::this_thread::sleep_for(std::chrono::seconds(1)); // wait for timer to finish running
        expect(false == sender->Test_IsTimerRunning) << "Timer running check" << fatal;

        sender->Close();

        expect(::FABRIC_HEALTH_STATE_OK == sender->Test_LatestHealthState) << "Latest health state check" << fatal;
        expect(2 == healthClient->NumberofReportsSent) << "Number of reports check" << fatal;
    }
    
    void Cases::TestWarningsWithinIntervalReport()
    {
        ReplicationEndpointId endpoint(Common::Guid::NewGuid(), 0);
        auto healthClient = HealthClient::Create(true);

        ReplicationTrace::WriteInfo(
            Source,
            "Start TestWarningsWithinIntervalReport. Partition = {0}", endpoint.PartitionId);
        
        auto sender = BatchedHealthReporter::Create(
            endpoint.PartitionId,
            endpoint,
            HealthReportType::SecondaryReplicationQueueStatus,
            TimeSpan::FromMilliseconds(50),
            healthClient);

        sender->ScheduleWarningReport(L"Temp");
        expect(true == sender->Test_IsTimerRunning) << "Timer running check" << fatal;
        sender->ScheduleWarningReport(L"Temp4");
        sender->ScheduleWarningReport(L"Temp3");
        sender->ScheduleWarningReport(L"Temp5");
        sender->ScheduleWarningReport(L"Temp2");
        std::this_thread::sleep_for(std::chrono::seconds(1)); // wait for timer to finish running
        expect(false == sender->Test_IsTimerRunning) << "Timer running check" << fatal;
        sender->Close();

        expect(::FABRIC_HEALTH_STATE_OK == sender->Test_LatestHealthState) << "Latest health state check" << fatal;
        expect(L"Temp2" == sender->Test_LatestDescription) << "Description check" << fatal;
        expect(2 == healthClient->NumberofReportsSent) << "Number of reports check" << fatal;
    }
 
    void Cases::TestWarningsWithinIntervalAndCloseImmediatelyReport()
    {
        ReplicationEndpointId endpoint(Common::Guid::NewGuid(), 0);
        auto healthClient = HealthClient::Create(true);

        ReplicationTrace::WriteInfo(
            Source,
            "Start TestWarningsWithinIntervalAndCloseImmediatelyReport. Partition = {0}", endpoint.PartitionId);
        
        auto sender = BatchedHealthReporter::Create(
            endpoint.PartitionId,
            endpoint,
            HealthReportType::SecondaryReplicationQueueStatus,
            TimeSpan::FromMilliseconds(50),
            healthClient);

        sender->ScheduleWarningReport(L"Temp");
        sender->ScheduleWarningReport(L"Temp1");
        sender->ScheduleWarningReport(L"Temp9");
        sender->ScheduleWarningReport(L"Temp2");
        expect(true == sender->Test_IsTimerRunning) << "Timer running check" << fatal;
        sender->Close();

        expect(false == sender->Test_IsTimerRunning) << "Timer running check" << fatal;
        expect(::FABRIC_HEALTH_STATE_OK == sender->Test_LatestHealthState) << "Latest health state check" << fatal;
        expect(L"Temp2" == sender->Test_LatestDescription) << "Description check" << fatal;
        expect(0 == healthClient->NumberofReportsSent) << "Number of reports check" << fatal;
    }

    void Cases::TestWarningsAndOkWithinIntervalReport()
    {
        ReplicationEndpointId endpoint(Common::Guid::NewGuid(), 0);
        auto healthClient = HealthClient::Create(true);

        ReplicationTrace::WriteInfo(
            Source,
            "Start TestWarningsAndOkWithinIntervalReport. Partition = {0}", endpoint.PartitionId);
        
        auto sender = BatchedHealthReporter::Create(
            endpoint.PartitionId,
            endpoint,
            HealthReportType::SecondaryReplicationQueueStatus,
            TimeSpan::FromMilliseconds(50),
            healthClient);

        sender->ScheduleWarningReport(L"Temp");
        sender->ScheduleWarningReport(L"Temp3");
        sender->ScheduleWarningReport(L"Temp5");
        sender->ScheduleWarningReport(L"Temp2");
        expect(true == sender->Test_IsTimerRunning) << "Timer running check" << fatal;
        sender->ScheduleOKReport();

        expect(false == sender->Test_IsTimerRunning) << "Timer running check" << fatal;
        sender->Close();

        expect(::FABRIC_HEALTH_STATE_OK == sender->Test_LatestHealthState) << "Latest health state check" << fatal;
        expect(L"" == sender->Test_LatestDescription) << "Description check" << fatal;
        expect(0 == healthClient->NumberofReportsSent) << "Number of reports check" << fatal;
    }

    void Cases::TestWarningAndOkin2IntervalsReport()
    {
        ReplicationEndpointId endpoint(Common::Guid::NewGuid(), 0);
        auto healthClient = HealthClient::Create(true);

        ReplicationTrace::WriteInfo(
            Source,
            "Start TestWarningAndOkin2IntervalsReport. Partition = {0}", endpoint.PartitionId);
        
        auto sender = BatchedHealthReporter::Create(
            endpoint.PartitionId,
            endpoint,
            HealthReportType::SecondaryReplicationQueueStatus,
            TimeSpan::FromMilliseconds(50),
            healthClient);

        sender->ScheduleWarningReport(L"Temp");
        std::this_thread::sleep_for(std::chrono::seconds(1));
        sender->ScheduleOKReport();

        expect(true == sender->Test_IsTimerRunning) << "Timer running check" << fatal;
        std::this_thread::sleep_for(std::chrono::seconds(1));

        expect(::FABRIC_HEALTH_STATE_OK == sender->Test_LatestHealthState) << "Latest health state check" << fatal;
        expect(L"" == sender->Test_LatestDescription) << "Description check" << fatal;
        expect(2 == healthClient->NumberofReportsSent) << "Number of reports check" << fatal;
    }
    
    void Cases::TestOksWithinIntervalReport()
    {
        ReplicationEndpointId endpoint(Common::Guid::NewGuid(), 0);
        auto healthClient = HealthClient::Create(true);

        ReplicationTrace::WriteInfo(
            Source,
            "Start TestOksWithinIntervalReport. Partition = {0}", endpoint.PartitionId);
        
        auto sender = BatchedHealthReporter::Create(
            endpoint.PartitionId,
            endpoint,
            HealthReportType::SecondaryReplicationQueueStatus,
            TimeSpan::FromMilliseconds(50),
            healthClient);

        sender->ScheduleWarningReport(L"Temp");
        expect(true == sender->Test_IsTimerRunning) << "Timer running check" << fatal;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        expect(false == sender->Test_IsTimerRunning) << "Timer running check" << fatal;
        sender->ScheduleOKReport();
        sender->ScheduleOKReport();
        sender->ScheduleOKReport();

        std::this_thread::sleep_for(std::chrono::seconds(1));
        expect(false == sender->Test_IsTimerRunning) << "Timer running check" << fatal;

        expect(::FABRIC_HEALTH_STATE_OK == sender->Test_LatestHealthState) << "Latest health state check" << fatal;
        expect(L"" == sender->Test_LatestDescription) << "Description check" << fatal;
        expect(2 == healthClient->NumberofReportsSent) << "Number of reports check" << fatal;
    }

    static const boost::ut::suite<"TestBatchedHealthReporterSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestBatchedHealthReporterSuite/TestDisabled"_test = [] { Cases().TestDisabled(); };
        "TestBatchedHealthReporterSuite/TestOk"_test = [] { Cases().TestOk(); };
        "TestBatchedHealthReporterSuite/TestSimpleWarningReport"_test = [] { Cases().TestSimpleWarningReport(); };
        "TestBatchedHealthReporterSuite/TestWarningsWithinIntervalReport"_test = [] { Cases().TestWarningsWithinIntervalReport(); };
        "TestBatchedHealthReporterSuite/TestWarningsWithinIntervalAndCloseImmediatelyReport"_test = [] { Cases().TestWarningsWithinIntervalAndCloseImmediatelyReport(); };
        "TestBatchedHealthReporterSuite/TestWarningsAndOkWithinIntervalReport"_test = [] { Cases().TestWarningsAndOkWithinIntervalReport(); };
        "TestBatchedHealthReporterSuite/TestWarningAndOkin2IntervalsReport"_test = [] { Cases().TestWarningAndOkin2IntervalsReport(); };
        "TestBatchedHealthReporterSuite/TestOksWithinIntervalReport"_test = [] { Cases().TestOksWithinIntervalReport(); };
    };
    }
}
