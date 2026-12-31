// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    namespace ReplicationComponent
    {
#define RE_GLOBAL_STATIC_SETTINGS_COUNT 0
#define RE_GLOBAL_DYNAMIC_SETTINGS_COUNT 20

#define RE_GLOBAL_SETTINGS_COUNT RE_GLOBAL_STATIC_SETTINGS_COUNT + RE_GLOBAL_DYNAMIC_SETTINGS_COUNT

#define RE_OVERRIDABLE_SETTINGS_COUNT 21

#define RE_SETTINGS_COUNT (RE_GLOBAL_SETTINGS_COUNT + RE_OVERRIDABLE_SETTINGS_COUNT)

// This macro defines all the settings in the replicator config that are GLOBAL
#define DECLARE_RE_GLOBAL_SETTINGS_PROPERTIES() \
            __declspec(property(get=get_MaxPendingAcknowledgements)) std::int64_t MaxPendingAcknowledgements ; \
            std::int64_t get_MaxPendingAcknowledgements() const; \
            __declspec(property(get=get_EnableReplicationOperationHeaderInBody)) bool EnableReplicationOperationHeaderInBody ; \
            bool get_EnableReplicationOperationHeaderInBody() const; \
            __declspec(property(get=get_TraceInterval)) Common::TimeSpan TraceInterval ; \
            Common::TimeSpan get_TraceInterval() const ;\
            __declspec(property(get=get_QueueFullTraceInterval)) Common::TimeSpan QueueFullTraceInterval ; \
            Common::TimeSpan get_QueueFullTraceInterval() const ;\
            __declspec(property(get=get_QueueHealthMonitoringInterval)) Common::TimeSpan QueueHealthMonitoringInterval ; \
            Common::TimeSpan get_QueueHealthMonitoringInterval() const ;\
            __declspec(property(get=get_SlowApiMonitoringInterval)) Common::TimeSpan SlowApiMonitoringInterval ; \
            Common::TimeSpan get_SlowApiMonitoringInterval() const ;\
            __declspec(property(get=get_QueueHealthWarningAtUsagePercent)) std::int64_t QueueHealthWarningAtUsagePercent ; \
            std::int64_t get_QueueHealthWarningAtUsagePercent() const; \
            __declspec(property(get=get_CompleteReplicateThreadCount)) std::int64_t CompleteReplicateThreadCount ; \
            std::int64_t get_CompleteReplicateThreadCount() const; \
            __declspec(property(get=get_AllowMultipleQuorumSet)) bool AllowMultipleQuorumSet; \
            bool get_AllowMultipleQuorumSet() const; \
            __declspec(property(get=get_EnableSlowIdleRestartForVolatile)) bool EnableSlowIdleRestartForVolatile; \
            bool get_EnableSlowIdleRestartForVolatile() const; \
            __declspec(property(get=get_EnableSlowIdleRestartForPersisted)) bool EnableSlowIdleRestartForPersisted; \
            bool get_EnableSlowIdleRestartForPersisted() const; \
            __declspec(property(get=get_SlowIdleRestartAtQueueUsagePercent)) std::int64_t SlowIdleRestartAtQueueUsagePercent ; \
            std::int64_t get_SlowIdleRestartAtQueueUsagePercent() const; \
            __declspec(property(get=get_EnableSlowActiveSecondaryRestartForVolatile)) bool EnableSlowActiveSecondaryRestartForVolatile; \
            bool get_EnableSlowActiveSecondaryRestartForVolatile() const; \
            __declspec(property(get=get_EnableSlowActiveSecondaryRestartForPersisted)) bool EnableSlowActiveSecondaryRestartForPersisted; \
            bool get_EnableSlowActiveSecondaryRestartForPersisted() const; \
            __declspec(property(get=get_SlowActiveSecondaryRestartAtQueueUsagePercent)) std::int64_t SlowActiveSecondaryRestartAtQueueUsagePercent ; \
            std::int64_t get_SlowActiveSecondaryRestartAtQueueUsagePercent() const; \
            __declspec(property(get=get_ActiveSecondaryCountAdditionalToWriteQuorumNotRestaredDueToSlowness)) std::int64_t ActiveSecondaryCountAdditionalToWriteQuorumNotRestaredDueToSlowness ; \
            std::int64_t get_ActiveSecondaryCountAdditionalToWriteQuorumNotRestaredDueToSlowness() const; \
            __declspec(property(get=get_SlowActiveSecondaryRestartAtAgeOfOldestPrimaryOperation)) Common::TimeSpan SlowActiveSecondaryRestartAtAgeOfOldestPrimaryOperation ; \
            Common::TimeSpan get_SlowActiveSecondaryRestartAtAgeOfOldestPrimaryOperation() const ;\
            __declspec(property(get=get_SecondaryProgressRateDecayFactor)) double SecondaryProgressRateDecayFactor ; \
            double get_SecondaryProgressRateDecayFactor() const; \
            __declspec(property(get=get_IdleReplicaMaxLagDurationBeforePromotion)) Common::TimeSpan IdleReplicaMaxLagDurationBeforePromotion ; \
            Common::TimeSpan get_IdleReplicaMaxLagDurationBeforePromotion() const ;\
            __declspec(property(get=get_SecondaryReplicatorBatchTracingArraySize)) std::int64_t SecondaryReplicatorBatchTracingArraySize ; \
            std::int64_t get_SecondaryReplicatorBatchTracingArraySize() const; \

// This macro defines all the settings in the replicator config that are overridable by the user using the CreateReplicator() API
#define DECLARE_RE_OVERRIDABLE_SETTINGS_PROPERTIES() \
            __declspec(property(get=get_RequireServiceAck)) bool RequireServiceAck; \
            bool get_RequireServiceAck() const; \
            __declspec(property(get=get_SecondaryClearAcknowledgedOperations)) bool SecondaryClearAcknowledgedOperations; \
            bool get_SecondaryClearAcknowledgedOperations() const; \
            __declspec(property(get=get_UseStreamFaultsAndEndOfStreamOperationAck,put=set_UseStreamFaultsAndEndOfStreamOperationAck)) bool UseStreamFaultsAndEndOfStreamOperationAck; \
            bool get_UseStreamFaultsAndEndOfStreamOperationAck() const; \
            void set_UseStreamFaultsAndEndOfStreamOperationAck(bool value); \
            __declspec(property(get=get_RetryInterval)) Common::TimeSpan RetryInterval ; \
            Common::TimeSpan get_RetryInterval() const ;\
            __declspec(property(get=get_BatchAckInterval)) Common::TimeSpan BatchAcknowledgementInterval; \
            Common::TimeSpan get_BatchAckInterval() const; \
            __declspec(property(get=get_PrimaryWaitForPendingQuorumsTimeout)) Common::TimeSpan PrimaryWaitForPendingQuorumsTimeout; \
            Common::TimeSpan get_PrimaryWaitForPendingQuorumsTimeout() const; \
            __declspec(property(get=get_InitialReplicationQueueSize)) std::int64_t InitialReplicationQueueSize ; \
            std::int64_t get_InitialReplicationQueueSize() const; \
            __declspec(property(get=get_MaxReplicationQueueSize)) std::int64_t MaxReplicationQueueSize ; \
            std::int64_t get_MaxReplicationQueueSize() const; \
            __declspec(property(get=get_InitialCopyQueueSize)) std::int64_t InitialCopyQueueSize ; \
            std::int64_t get_InitialCopyQueueSize() const; \
            __declspec(property(get=get_MaxCopyQueueSize)) std::int64_t MaxCopyQueueSize ; \
            std::int64_t get_MaxCopyQueueSize() const; \
            __declspec(property(get=get_MaxReplicationQueueMemorySize)) std::int64_t MaxReplicationQueueMemorySize ; \
            std::int64_t get_MaxReplicationQueueMemorySize() const; \
            __declspec(property(get=get_MaxReplicationMessageSize)) std::int64_t MaxReplicationMessageSize ; \
            std::int64_t get_MaxReplicationMessageSize() const; \
            __declspec(property(get=get_InitialPrimaryReplicationQueueSize)) std::int64_t InitialPrimaryReplicationQueueSize ; \
            std::int64_t get_InitialPrimaryReplicationQueueSize() const; \
            __declspec(property(get=get_MaxPrimaryReplicationQueueSize)) std::int64_t MaxPrimaryReplicationQueueSize ; \
            std::int64_t get_MaxPrimaryReplicationQueueSize() const; \
            __declspec(property(get=get_MaxPrimaryReplicationQueueMemorySize)) std::int64_t MaxPrimaryReplicationQueueMemorySize ; \
            std::int64_t get_MaxPrimaryReplicationQueueMemorySize() const; \
            __declspec(property(get=get_InitialSecondaryReplicationQueueSize)) std::int64_t InitialSecondaryReplicationQueueSize ; \
            std::int64_t get_InitialSecondaryReplicationQueueSize() const; \
            __declspec(property(get=get_MaxSecondaryReplicationQueueSize)) std::int64_t MaxSecondaryReplicationQueueSize ; \
            std::int64_t get_MaxSecondaryReplicationQueueSize() const; \
            __declspec(property(get=get_MaxSecondaryReplicationQueueMemorySize)) std::int64_t MaxSecondaryReplicationQueueMemorySize ; \
            std::int64_t get_MaxSecondaryReplicationQueueMemorySize() const; \
            __declspec(property(get=get_ReplicatorAddress)) std::wstring ReplicatorAddress ; \
            std::wstring get_ReplicatorAddress() const; \
            __declspec(property(get=get_ReplicatorListenAddress)) std::wstring ReplicatorListenAddress ; \
            std::wstring get_ReplicatorListenAddress() const; \
            __declspec(property(get=get_ReplicatorPublishAddress)) std::wstring ReplicatorPublishAddress ; \
            std::wstring get_ReplicatorPublishAddress() const; \

#define DEFINE_GETCONFIG_METHOD() \
            void GetReplicatorSettingsStructValues(Reliability::ReplicationComponent::REConfigValues & config) const \
                    { \
                config.InitialReplicationQueueSize = static_cast<std::uint32_t>(this->InitialReplicationQueueSize); \
                config.MaxReplicationQueueSize = static_cast<std::uint32_t>(this->MaxReplicationQueueSize); \
                config.MaxReplicationQueueMemorySize = static_cast<std::uint32_t>(this->MaxReplicationQueueMemorySize); \
                config.InitialPrimaryReplicationQueueSize = static_cast<std::uint32_t>(this->InitialPrimaryReplicationQueueSize); \
                config.MaxPrimaryReplicationQueueSize = static_cast<std::uint32_t>(this->MaxPrimaryReplicationQueueSize); \
                config.MaxPrimaryReplicationQueueMemorySize = static_cast<std::uint32_t>(this->MaxPrimaryReplicationQueueMemorySize); \
                config.InitialSecondaryReplicationQueueSize = static_cast<std::uint32_t>(this->InitialSecondaryReplicationQueueSize); \
                config.MaxSecondaryReplicationQueueSize = static_cast<std::uint32_t>(this->MaxSecondaryReplicationQueueSize); \
                config.MaxSecondaryReplicationQueueMemorySize = static_cast<std::uint32_t>(this->MaxSecondaryReplicationQueueMemorySize); \
                config.InitialCopyQueueSize = static_cast<std::uint32_t>(this->InitialCopyQueueSize); \
                config.MaxCopyQueueSize = static_cast<std::uint32_t>(this->MaxCopyQueueSize); \
                config.BatchAcknowledgementInterval = this->BatchAcknowledgementInterval; \
                config.MaxReplicationMessageSize = static_cast<std::uint32_t>(this->MaxReplicationMessageSize); \
                config.RequireServiceAck = this->RequireServiceAck; \
                config.ReplicatorAddress = this->ReplicatorAddress; \
                config.ReplicatorListenAddress = this->ReplicatorListenAddress; \
                config.ReplicatorPublishAddress = this->ReplicatorPublishAddress; \
                config.SecondaryClearAcknowledgedOperations = this->SecondaryClearAcknowledgedOperations; \
                config.UseStreamFaultsAndEndOfStreamOperationAck = this->UseStreamFaultsAndEndOfStreamOperationAck; \
                config.RetryInterval = this->RetryInterval; \
                config.PrimaryWaitForPendingQuorumsTimeout = this->PrimaryWaitForPendingQuorumsTimeout; \
            } \

#define RE_CONFIG_PROPERTIES(section_name, batch_acknowledgement_interval, max_primary_replication_queue_size, max_primary_replication_queue_memory_size, max_secondary_replication_queue_size, max_secondary_replication_queue_memory_size) \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, InitialReplicationQueueSize, 64, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, MaxReplicationQueueSize, 1024, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, MaxReplicationQueueMemorySize, 0, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, InitialCopyQueueSize, 64, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, MaxCopyQueueSize, 1024, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(Common::TimeSpan, section_name, BatchAcknowledgementInterval, Common::TimeSpan::FromMilliseconds(batch_acknowledgement_interval), Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, MaxPendingAcknowledgements, 32, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(bool, section_name, EnableReplicationOperationHeaderInBody, true, Common::ConfigEntryUpgradePolicy::Dynamic); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, MaxReplicationMessageSize, 52428800, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(bool, section_name, RequireServiceAck, false, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(std::wstring, section_name, ReplicatorAddress, L"localhost:0", Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(std::wstring, section_name, ReplicatorListenAddress, L"localhost:0", Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(std::wstring, section_name, ReplicatorPublishAddress, L"localhost:0", Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(bool, section_name, SecondaryClearAcknowledgedOperations, false, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(bool, section_name, UseStreamFaultsAndEndOfStreamOperationAck, false, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, InitialPrimaryReplicationQueueSize, 64, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, MaxPrimaryReplicationQueueSize, max_primary_replication_queue_size, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, MaxPrimaryReplicationQueueMemorySize, max_primary_replication_queue_memory_size, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, InitialSecondaryReplicationQueueSize, 64, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, MaxSecondaryReplicationQueueSize, max_secondary_replication_queue_size, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, MaxSecondaryReplicationQueueMemorySize, max_secondary_replication_queue_memory_size, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(Common::TimeSpan, section_name, PrimaryWaitForPendingQuorumsTimeout, Common::TimeSpan::Zero, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(Common::TimeSpan, section_name, QueueHealthMonitoringInterval, Common::TimeSpan::FromSeconds(30), Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(unsigned int, section_name, QueueHealthWarningAtUsagePercent, 80, Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(Common::TimeSpan, section_name, SlowApiMonitoringInterval, Common::TimeSpan::FromSeconds(120), Common::ConfigEntryUpgradePolicy::Static); \
            PUBLIC_CONFIG_ENTRY(Common::TimeSpan, section_name, RetryInterval, Common::TimeSpan::FromSeconds(5), Common::ConfigEntryUpgradePolicy::Static); \
            \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, CompleteReplicateThreadCount, 0, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(bool, section_name, AllowMultipleQuorumSet, true, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(Common::TimeSpan, section_name, TraceInterval, Common::TimeSpan::FromSeconds(30), Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(Common::TimeSpan, section_name, QueueFullTraceInterval, Common::TimeSpan::FromSeconds(10), Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(bool, section_name, EnableSlowIdleRestartForVolatile, false, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(bool, section_name, EnableSlowIdleRestartForPersisted, true, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, SlowIdleRestartAtQueueUsagePercent, 85, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(bool, section_name, EnableSlowActiveSecondaryRestartForVolatile, false, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(bool, section_name, EnableSlowActiveSecondaryRestartForPersisted, true, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, SlowActiveSecondaryRestartAtQueueUsagePercent, 90, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, ActiveSecondaryCountAdditionalToWriteQuorumNotRestaredDueToSlowness, 0, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(Common::TimeSpan, section_name, SlowActiveSecondaryRestartAtAgeOfOldestPrimaryOperation, Common::TimeSpan::FromSeconds(120), Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(double, section_name, SecondaryProgressRateDecayFactor, 0.5, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(Common::TimeSpan, section_name, IdleReplicaMaxLagDurationBeforePromotion, Common::TimeSpan::FromSeconds(60), Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, SecondaryReplicatorBatchTracingArraySize, 32, Common::ConfigEntryUpgradePolicy::Dynamic); \

// -----------------------------------------------------------------------------------------
            // NOTE - Update the list of configs in ReplicatorSettings.cpp when new configs that 
            // have a corresponding entry in the public structure - FABRIC_REPLICATOR_SETTINGS are added 
            // -----------------------------------------------------------------------------------------

#define RE_INTERNAL_CONFIG_PROPERTIES(section_name, batch_acknowledgement_interval, max_primary_replication_queue_size, max_primary_replication_queue_memory_size, max_secondary_replication_queue_size, max_secondary_replication_queue_memory_size) \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, InitialReplicationQueueSize, 64, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, MaxReplicationQueueSize, 1024, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, MaxReplicationQueueMemorySize, max_primary_replication_queue_memory_size, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, InitialCopyQueueSize, 64, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, MaxCopyQueueSize, 1024, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(Common::TimeSpan, section_name, BatchAcknowledgementInterval, Common::TimeSpan::FromMilliseconds(batch_acknowledgement_interval), Common::ConfigEntryUpgradePolicy::Static); \
            DEPRECATED_CONFIG_ENTRY(unsigned int, section_name, MaxPendingAcknowledgements, 0, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(bool, section_name, EnableReplicationOperationHeaderInBody, true, Common::ConfigEntryUpgradePolicy::Dynamic); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, MaxReplicationMessageSize, 52428800, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(bool, section_name, RequireServiceAck, false, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(std::wstring, section_name, ReplicatorAddress, L"localhost:0", Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(std::wstring, section_name, ReplicatorListenAddress, L"localhost:0", Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(std::wstring, section_name, ReplicatorPublishAddress, L"localhost:0", Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(bool, section_name, SecondaryClearAcknowledgedOperations, false, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(bool, section_name, UseStreamFaultsAndEndOfStreamOperationAck, true, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, InitialPrimaryReplicationQueueSize, 64, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, MaxPrimaryReplicationQueueSize, max_primary_replication_queue_size, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, MaxPrimaryReplicationQueueMemorySize, max_primary_replication_queue_memory_size, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, InitialSecondaryReplicationQueueSize, 64, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, MaxSecondaryReplicationQueueSize, max_secondary_replication_queue_size, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(unsigned int, section_name, MaxSecondaryReplicationQueueMemorySize, max_secondary_replication_queue_memory_size, Common::ConfigEntryUpgradePolicy::Static); \
            INTERNAL_CONFIG_ENTRY(Common::TimeSpan, section_name, PrimaryWaitForPendingQuorumsTimeout, Common::TimeSpan::Zero, Common::ConfigEntryUpgradePolicy::Static); \
            DEPRECATED_CONFIG_ENTRY(Common::TimeSpan, section_name, QueueHealthMonitoringInterval, Common::TimeSpan::FromSeconds(30), Common::ConfigEntryUpgradePolicy::Static); \
            DEPRECATED_CONFIG_ENTRY(unsigned int, section_name, QueueHealthWarningAtUsagePercent, 80, Common::ConfigEntryUpgradePolicy::Static); \
            DEPRECATED_CONFIG_ENTRY(Common::TimeSpan, section_name, SlowApiMonitoringInterval, Common::TimeSpan::FromSeconds(120), Common::ConfigEntryUpgradePolicy::Static); \
            \
            INTERNAL_CONFIG_ENTRY(Common::TimeSpan, section_name, RetryInterval, Common::TimeSpan::FromSeconds(5), Common::ConfigEntryUpgradePolicy::Static); \
            DEPRECATED_CONFIG_ENTRY(unsigned int, section_name, CompleteReplicateThreadCount, 0, Common::ConfigEntryUpgradePolicy::Static); \
            DEPRECATED_CONFIG_ENTRY(bool, section_name, AllowMultipleQuorumSet, true, Common::ConfigEntryUpgradePolicy::Static); \
            DEPRECATED_CONFIG_ENTRY(Common::TimeSpan, section_name, TraceInterval, Common::TimeSpan::FromSeconds(30), Common::ConfigEntryUpgradePolicy::Dynamic); \
            DEPRECATED_CONFIG_ENTRY(Common::TimeSpan, section_name, QueueFullTraceInterval, Common::TimeSpan::FromSeconds(10), Common::ConfigEntryUpgradePolicy::Dynamic); \
            DEPRECATED_CONFIG_ENTRY(bool, section_name, EnableSlowIdleRestartForVolatile, false, Common::ConfigEntryUpgradePolicy::Dynamic); \
            DEPRECATED_CONFIG_ENTRY(bool, section_name, EnableSlowIdleRestartForPersisted, true, Common::ConfigEntryUpgradePolicy::Dynamic); \
            DEPRECATED_CONFIG_ENTRY(unsigned int, section_name, SlowIdleRestartAtQueueUsagePercent, 85, Common::ConfigEntryUpgradePolicy::Dynamic); \
            DEPRECATED_CONFIG_ENTRY(bool, section_name, EnableSlowActiveSecondaryRestartForVolatile, false, Common::ConfigEntryUpgradePolicy::Dynamic); \
            DEPRECATED_CONFIG_ENTRY(bool, section_name, EnableSlowActiveSecondaryRestartForPersisted, true, Common::ConfigEntryUpgradePolicy::Dynamic); \
            DEPRECATED_CONFIG_ENTRY(unsigned int, section_name, SlowActiveSecondaryRestartAtQueueUsagePercent, 90, Common::ConfigEntryUpgradePolicy::Dynamic); \
            DEPRECATED_CONFIG_ENTRY(unsigned int, section_name, ActiveSecondaryCountAdditionalToWriteQuorumNotRestaredDueToSlowness, 0, Common::ConfigEntryUpgradePolicy::Dynamic); \
            DEPRECATED_CONFIG_ENTRY(Common::TimeSpan, section_name, SlowActiveSecondaryRestartAtAgeOfOldestPrimaryOperation, Common::TimeSpan::FromSeconds(120), Common::ConfigEntryUpgradePolicy::Dynamic); \
            DEPRECATED_CONFIG_ENTRY(double, section_name, SecondaryProgressRateDecayFactor, 0.5, Common::ConfigEntryUpgradePolicy::Dynamic); \
            DEPRECATED_CONFIG_ENTRY(Common::TimeSpan, section_name, IdleReplicaMaxLagDurationBeforePromotion, Common::TimeSpan::FromSeconds(60), Common::ConfigEntryUpgradePolicy::Dynamic); \
            DEPRECATED_CONFIG_ENTRY(unsigned int, section_name, SecondaryReplicatorBatchTracingArraySize, 32, Common::ConfigEntryUpgradePolicy::Dynamic); \
            \
            \
            DEFINE_GETCONFIG_METHOD()
    }
}
