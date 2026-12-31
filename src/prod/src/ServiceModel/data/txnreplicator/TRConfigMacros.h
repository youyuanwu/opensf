// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace TxnReplicator
{

#define TR_GLOBAL_SETTINGS_COUNT 10
#define TR_OVERRIDABLE_STATIC_SETTINGS_COUNT 9
#define TR_OVERRIDABLE_DYNAMIC_SETTINGS_COUNT 11
#define TR_OVERRIDABLE_SETTINGS_COUNT (TR_OVERRIDABLE_STATIC_SETTINGS_COUNT + TR_OVERRIDABLE_DYNAMIC_SETTINGS_COUNT)

#define TR_SETTINGS_COUNT (TR_GLOBAL_SETTINGS_COUNT + TR_OVERRIDABLE_SETTINGS_COUNT)

#define DEFINE_TR_OVERRIDEABLE_CONFIG_PROPERTIES() \
            __declspec(property(get=get_CheckpointThresholdInMB)) std::int64_t CheckpointThresholdInMB ; \
            std::int64_t get_CheckpointThresholdInMB() const; \
            __declspec(property(get=get_SlowApiMonitoringDuration)) Common::TimeSpan SlowApiMonitoringDuration ; \
            Common::TimeSpan get_SlowApiMonitoringDuration() const ;\
            __declspec(property(get=get_MaxAccumulatedBackupLogSizeInMB)) std::int64_t MaxAccumulatedBackupLogSizeInMB ; \
            std::int64_t get_MaxAccumulatedBackupLogSizeInMB() const; \
            __declspec(property(get=get_MinLogSizeInMB)) std::int64_t MinLogSizeInMB; \
            std::int64_t get_MinLogSizeInMB() const; \
            __declspec(property(get=get_TruncationThresholdFactor)) std::int64_t TruncationThresholdFactor; \
            std::int64_t get_TruncationThresholdFactor() const; \
            __declspec(property(get=get_ThrottlingThresholdFactor)) std::int64_t ThrottlingThresholdFactor; \
            std::int64_t get_ThrottlingThresholdFactor() const; \
            __declspec(property(get=get_MaxRecordSizeInKB)) std::int64_t MaxRecordSizeInKB; \
            std::int64_t get_MaxRecordSizeInKB() const; \
            __declspec(property(get=get_MaxStreamSizeInMB)) std::int64_t MaxStreamSizeInMB; \
            std::int64_t get_MaxStreamSizeInMB() const; \
            __declspec(property(get=get_MaxWriteQueueDepthInKB)) std::int64_t MaxWriteQueueDepthInKB; \
            std::int64_t get_MaxWriteQueueDepthInKB() const; \
            __declspec(property(get=get_MaxMetadataSizeInKB)) std::int64_t MaxMetadataSizeInKB; \
            std::int64_t get_MaxMetadataSizeInKB() const; \
            __declspec(property(get=get_SerializationVersion)) std::int64_t SerializationVersion; \
            std::int64_t get_SerializationVersion() const; \
            __declspec(property(get=get_EnableIncrementalBackupsAcrossReplicas)) bool EnableIncrementalBackupsAcrossReplicas; \
            bool get_EnableIncrementalBackupsAcrossReplicas() const; \
            __declspec(property(get=get_OptimizeForLocalSSD)) bool OptimizeForLocalSSD; \
            bool get_OptimizeForLocalSSD() const; \
            __declspec(property(get=get_OptimizeLogForLowerDiskUsage)) bool OptimizeLogForLowerDiskUsage; \
            bool get_OptimizeLogForLowerDiskUsage() const; \
            __declspec(property(get=get_EnableSecondaryCommitApplyAcknowledgement)) bool EnableSecondaryCommitApplyAcknowledgement; \
            bool get_EnableSecondaryCommitApplyAcknowledgement() const; \
            __declspec(property(get=get_SlowLogIODuration)) Common::TimeSpan SlowLogIODuration ; \
            Common::TimeSpan get_SlowLogIODuration() const ;\
            __declspec(property(get=get_SlowLogIOCountThreshold)) std::int64_t SlowLogIOCountThreshold; \
            std::int64_t get_SlowLogIOCountThreshold() const; \
            __declspec(property(get=get_SlowLogIOTimeThreshold)) Common::TimeSpan SlowLogIOTimeThreshold ; \
            Common::TimeSpan get_SlowLogIOTimeThreshold() const ;\
            __declspec(property(get=get_SlowLogIOHealthReportTTL)) Common::TimeSpan SlowLogIOHealthReportTTL ; \
            Common::TimeSpan get_SlowLogIOHealthReportTTL() const ;\
            __declspec(property(get=get_TruncationInterval)) Common::TimeSpan TruncationInterval ; \
            Common::TimeSpan get_TruncationInterval() const ;\

#define DEFINE_TR_GLOBAL_CONFIG_PROPERTIES() \
            __declspec(property(get=get_ReadAheadCacheSizeInKb)) std::int64_t ReadAheadCacheSizeInKb ; \
            std::int64_t get_ReadAheadCacheSizeInKb() const; \
            __declspec(property(get=get_CopyBatchSizeInKb)) std::int64_t CopyBatchSizeInKb ; \
            std::int64_t get_CopyBatchSizeInKb() const; \
            __declspec(property(get=get_ProgressVectorMaxEntries)) std::int64_t ProgressVectorMaxEntries ; \
            std::int64_t get_ProgressVectorMaxEntries() const; \
            __declspec(property(get=get_TestLoggingEngine)) std::wstring Test_LoggingEngine ; \
            std::wstring get_TestLoggingEngine() const; \
            __declspec(property(get=get_TestLogMinDelayIntervalInMilliseconds)) std::int64_t Test_LogMinDelayIntervalMilliseconds; \
            std::int64_t get_TestLogMinDelayIntervalInMilliseconds() const; \
            __declspec(property(get=get_TestLogMaxDelayIntervalInMilliseconds)) std::int64_t Test_LogMaxDelayIntervalMilliseconds; \
            std::int64_t get_TestLogMaxDelayIntervalInMilliseconds() const; \
            __declspec(property(get=get_TestLogDelayRatio)) double Test_LogDelayRatio ; \
            double get_TestLogDelayRatio() const; \
            __declspec(property(get=get_TestLogDelayProcessExitRatio)) double Test_LogDelayProcessExitRatio ; \
            double get_TestLogDelayProcessExitRatio() const; \
            __declspec(property(get=get_FlushedRecordsTraceVectorSize)) std::int64_t FlushedRecordsTraceVectorSize ; \
            std::int64_t get_FlushedRecordsTraceVectorSize() const; \
            std::wstring get_DispatchingMode() const; \
            __declspec(property(get=get_DispatchingMode)) std::wstring DispatchingMode; \

#define DEFINE_GET_TR_CONFIG_METHOD() \
            void GetTransactionalReplicatorSettingsStructValues(TxnReplicator::TRConfigValues & config) const \
            GET_TR_CONFIG_METHOD_BODY()

#define GET_TR_CONFIG_METHOD_BODY() \
                    { \
                config.CheckpointThresholdInMB = static_cast<std::uint32_t>(this->CheckpointThresholdInMB); \
                config.SlowApiMonitoringDuration = this->SlowApiMonitoringDuration; \
                config.MaxAccumulatedBackupLogSizeInMB = static_cast<std::uint32_t>(this->MaxAccumulatedBackupLogSizeInMB); \
                config.MinLogSizeInMB = static_cast<std::uint32_t>(this->MinLogSizeInMB); \
                config.TruncationThresholdFactor = static_cast<std::uint32_t>(this->TruncationThresholdFactor); \
                config.ThrottlingThresholdFactor = static_cast<std::uint32_t>(this->ThrottlingThresholdFactor); \
                config.MaxRecordSizeInKB = static_cast<std::uint32_t>(this->MaxRecordSizeInKB); \
                config.MaxStreamSizeInMB = static_cast<std::uint32_t>(this->MaxStreamSizeInMB); \
                config.MaxWriteQueueDepthInKB = static_cast<std::uint32_t>(this->MaxWriteQueueDepthInKB); \
                config.MaxMetadataSizeInKB = static_cast<std::uint32_t>(this->MaxMetadataSizeInKB); \
                config.SerializationVersion = static_cast<std::uint32_t>(this->SerializationVersion); \
                config.EnableIncrementalBackupsAcrossReplicas = this->EnableIncrementalBackupsAcrossReplicas; \
                config.OptimizeForLocalSSD = this->OptimizeForLocalSSD; \
                config.OptimizeLogForLowerDiskUsage = this->OptimizeLogForLowerDiskUsage; \
                config.EnableSecondaryCommitApplyAcknowledgement = this->EnableSecondaryCommitApplyAcknowledgement; \
                config.SlowLogIODuration = this->SlowLogIODuration; \
                config.SlowLogIOCountThreshold = static_cast<std::uint32_t>(this->SlowLogIOCountThreshold); \
                config.SlowLogIOTimeThreshold = this->SlowLogIOTimeThreshold; \
                config.SlowLogIOHealthReportTTL = this->SlowLogIOHealthReportTTL; \
                config.TruncationInterval = this->TruncationInterval; \
            }; \

#define DEFINE_TR_PRIVATE_CONFIG_MEMBERS() \
            Common::TimeSpan slowApiMonitoringDuration_; \
            std::int64_t checkpointThresholdInMB_; \
            std::int64_t maxAccumulatedBackupLogSizeInMB_; \
            std::int64_t minLogSizeInMB_; \
            std::int64_t truncationThresholdFactor_; \
            std::int64_t throttlingThresholdFactor_; \
            std::int64_t maxRecordSizeInKB_; \
            std::int64_t maxStreamSizeInMB_; \
            std::int64_t maxWriteQueueDepthInKB_;  \
            std::int64_t maxMetadataSizeInKB_;  \
            std::int64_t slowLogIOCountThreshold_;  \
            std::int64_t serializationVersion_; \
            bool enableIncrementalBackupsAcrossReplicas_; \
            bool optimizeForLocalSSD_;  \
            bool optimizeLogForLowerDiskUsage_;  \
            bool enableSecondaryCommitApplyAcknowledgement_;  \
            Common::TimeSpan slowLogIODuration_; \
            Common::TimeSpan slowLogIOTimeThreshold_; \
            Common::TimeSpan slowLogIOHealthReportTTL_; \
            Common::TimeSpan truncationInterval_;

#define DEFINE_TR_PRIVATE_GLOBAL_CONFIG_MEMBERS() \
            std::int64_t readAheadCacheSizeInKb_; \
            std::int64_t copyBatchSizeInKb_; \
            std::int64_t progressVectorMaxEntries_; \
            std::int64_t flushedRecordsTraceVectorSize_; \
            std::wstring test_LoggingEngine_; \
            std::int64_t test_LogMinDelayIntervalMilliseconds_; \
            std::int64_t test_LogMaxDelayIntervalMilliseconds_; \
            double test_LogDelayRatio_; \
            double test_LogDelayProcessExitRatio_; \
            std::wstring dispatchingMode_; \

/*ProgressVectorMaxEntires is set to the maximum number of records that can be traced*/
#define TR_CONFIG_PROPERTIES(section_name)\
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, CheckpointThresholdInMB, 50, Common::ConfigEntryUpgradePolicy::Dynamic); \
            PUBLIC_CONFIG_ENTRY(Common::TimeSpan, section_name, SlowApiMonitoringDuration, Common::TimeSpan::FromSeconds(300), Common::ConfigEntryUpgradePolicy::Dynamic); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, MaxAccumulatedBackupLogSizeInMB, 800, Common::ConfigEntryUpgradePolicy::Dynamic); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, MinLogSizeInMB, 0, Common::ConfigEntryUpgradePolicy::Dynamic); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, TruncationThresholdFactor, 2, Common::ConfigEntryUpgradePolicy::Dynamic); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, ThrottlingThresholdFactor, 4, Common::ConfigEntryUpgradePolicy::Dynamic); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, MaxRecordSizeInKB, 1024, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, MaxWriteQueueDepthInKB, 0, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, MaxMetadataSizeInKB, 4, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(bool, section_name, OptimizeForLocalSSD, false, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(bool, section_name, OptimizeLogForLowerDiskUsage, true, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, ReadAheadCacheSizeInKb, 1024, Common::ConfigEntryUpgradePolicy::Dynamic); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, CopyBatchSizeInKb, 64, Common::ConfigEntryUpgradePolicy::Dynamic); \
            PUBLIC_CONFIG_ENTRY(Common::TimeSpan, section_name, SlowLogIODuration, Common::TimeSpan::FromSeconds(1), Common::ConfigEntryUpgradePolicy::Dynamic); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, SlowLogIOCountThreshold, 60, Common::ConfigEntryUpgradePolicy::Dynamic); \
            PUBLIC_CONFIG_ENTRY(Common::TimeSpan, section_name, SlowLogIOTimeThreshold, Common::TimeSpan::FromSeconds(60), Common::ConfigEntryUpgradePolicy::Dynamic); \
            PUBLIC_CONFIG_ENTRY(Common::TimeSpan, section_name, SlowLogIOHealthReportTTL, Common::TimeSpan::FromSeconds(60), Common::ConfigEntryUpgradePolicy::Dynamic); \
            PUBLIC_CONFIG_ENTRY(Common::TimeSpan, section_name, TruncationInterval, Common::TimeSpan::FromSeconds(0), Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(bool, section_name, EnableSecondaryCommitApplyAcknowledgement, false, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, MaxStreamSizeInMB, 1024, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, ProgressVectorMaxEntries, 800, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, FlushedRecordsTraceVectorSize, 32, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, SerializationVersion, 0, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(bool, section_name, EnableIncrementalBackupsAcrossReplicas, false, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(std::wstring, section_name, DispatchingMode, L"", Common::ConfigEntryUpgradePolicy::Dynamic); \
            TEST_CONFIG_ENTRY(std::wstring, section_name, Test_LoggingEngine, L"ktl", Common::ConfigEntryUpgradePolicy::NotAllowed); \
            TEST_CONFIG_ENTRY(unsigned int, section_name, Test_LogMinDelayIntervalMilliseconds, 0, Common::ConfigEntryUpgradePolicy::Dynamic); \
            TEST_CONFIG_ENTRY(unsigned int, section_name, Test_LogMaxDelayIntervalMilliseconds, 0, Common::ConfigEntryUpgradePolicy::Dynamic); \
            TEST_CONFIG_ENTRY(double, section_name, Test_LogDelayRatio, 0, Common::ConfigEntryUpgradePolicy::Dynamic, Common::InRange<double>(0.0, 1.0)); \
            TEST_CONFIG_ENTRY(double, section_name, Test_LogDelayProcessExitRatio, 0, Common::ConfigEntryUpgradePolicy::Dynamic, Common::InRange<double>(0.0, 1.0)); \

/*ProgressVectorMaxEntires is set to the maximum number of records that can be traced*/
#define TR_INTERNAL_CONFIG_PROPERTIES(section_name)\
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, CheckpointThresholdInMB, 50, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(Common::TimeSpan, section_name, SlowApiMonitoringDuration, Common::TimeSpan::FromSeconds(300), Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, MaxAccumulatedBackupLogSizeInMB, 800, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, MinLogSizeInMB, 0, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, TruncationThresholdFactor, 2, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, ThrottlingThresholdFactor, 4, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, MaxRecordSizeInKB, 1024, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, MaxWriteQueueDepthInKB, 0, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, MaxMetadataSizeInKB, 4, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(bool, section_name, OptimizeForLocalSSD, false, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(bool, section_name, OptimizeLogForLowerDiskUsage, true, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(bool, section_name, EnableSecondaryCommitApplyAcknowledgement, false, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, MaxStreamSizeInMB, 1024, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, ReadAheadCacheSizeInKb, 1024, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, CopyBatchSizeInKb, 64, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, SerializationVersion, 1, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(bool, section_name, EnableIncrementalBackupsAcrossReplicas, false, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(Common::TimeSpan, section_name, SlowLogIODuration, Common::TimeSpan::FromSeconds(1), Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, SlowLogIOCountThreshold, 60, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(Common::TimeSpan, section_name, SlowLogIOTimeThreshold, Common::TimeSpan::FromSeconds(60), Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(Common::TimeSpan, section_name, SlowLogIOHealthReportTTL, Common::TimeSpan::FromSeconds(60), Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, ProgressVectorMaxEntries, 800, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, FlushedRecordsTraceVectorSize, 32, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(Common::TimeSpan, section_name, TruncationInterval, Common::TimeSpan::FromSeconds(0), Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(std::wstring, section_name, DispatchingMode, L"", Common::ConfigEntryUpgradePolicy::Dynamic); \
            TEST_CONFIG_ENTRY(std::wstring, section_name, Test_LoggingEngine, L"ktl", Common::ConfigEntryUpgradePolicy::NotAllowed); \
            TEST_CONFIG_ENTRY(unsigned int, section_name, Test_LogMinDelayIntervalMilliseconds, 0, Common::ConfigEntryUpgradePolicy::Dynamic); \
            TEST_CONFIG_ENTRY(unsigned int, section_name, Test_LogMaxDelayIntervalMilliseconds, 0, Common::ConfigEntryUpgradePolicy::Dynamic); \
            TEST_CONFIG_ENTRY(double, section_name, Test_LogDelayRatio, 0, Common::ConfigEntryUpgradePolicy::Dynamic, Common::InRange<double>(0.0, 1.0)); \
            TEST_CONFIG_ENTRY(double, section_name, Test_LogDelayProcessExitRatio, 0, Common::ConfigEntryUpgradePolicy::Dynamic, Common::InRange<double>(0.0, 1.0)); \
            \
            DEFINE_GET_TR_CONFIG_METHOD()

}


