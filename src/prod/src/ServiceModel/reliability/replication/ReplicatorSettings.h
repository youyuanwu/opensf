// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/ComPointerFwd.h"
#include "Common/Win32Types.h"

struct IFabricCodePackageActivationContext;
struct IFabricConfigurationPackage;
struct IFabricReplicatorSettingsResult;

namespace Common { class ScopedHeap; }

namespace Reliability
{
    namespace ReplicationComponent
    {
        class ReplicatorSettings;
        typedef std::unique_ptr<ReplicatorSettings> ReplicatorSettingsUPtr;

        class ReplicatorSettings
        {
        public:
            // Factory method that loads the settings from configuration package.
            // All replicator settings, except for security settings are loaded.
            // For loading security settings, use similar factory method defined in transport
            static Common::SfResult FromConfig(
                Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
                std::wstring const & configurationPackageName,
                std::wstring const & sectionName,
                std::wstring const & hostName,
                std::wstring const & publishHostName,
                IFabricReplicatorSettingsResult ** replicatorSettings);

             // Used by internal services that load replicator settings from the config
            static Common::ErrorCode FromConfig(
                REConfigBase const& reConfig,
                std::wstring const& replicatorAddress,
                std::wstring const& replicatorListenAddress,
                std::wstring const& replicatorPublishAddress,
                Transport::SecuritySettings const& securitySettings,
                ReplicatorSettingsUPtr & output);

            static Common::ErrorCode FromPublicApi(
                FABRIC_REPLICATOR_SETTINGS const& replicatorSettings,
                ReplicatorSettingsUPtr & output);

            // Primarily Used during UpdateReplicatorSettings call of internal components which allows for only changes in the security settings
            static Common::ErrorCode FromSecuritySettings(
                Transport::SecuritySettings const& securitySettings,
                ReplicatorSettingsUPtr & output);

            static bool IsReplicatorEx1FlagsUsed(Common::Win32ULong const & flags);

            static bool IsReplicatorEx2FlagsUsed(Common::Win32ULong const & flags);

            static bool IsReplicatorEx3FlagsUsed(Common::Win32ULong const & flags);

            static bool IsReplicatorEx4FlagsUsed(Common::Win32ULong const & flags);

            DECLARE_RE_OVERRIDABLE_SETTINGS_PROPERTIES()

            __declspec(property(get=get_Flags)) Common::Win32ULong Flags;
            Common::Win32ULong get_Flags() const
            {
                return flags_;
            }

            __declspec(property(get=get_SecuritySettings)) Transport::SecuritySettings const & SecuritySettings ;
            Transport::SecuritySettings const & get_SecuritySettings() const
            {
                return securitySettings_;
            }

            void ToPublicApi(
                Common::ScopedHeap & heap,
                FABRIC_REPLICATOR_SETTINGS & replicatorSettings) const;

            ReplicatorSettingsUPtr Clone() const;

        private:

            ReplicatorSettings();
            ReplicatorSettings(ReplicatorSettings const&);

            void SetSecuritySettings(Transport::SecuritySettings const & settings)
            {
                securitySettings_ = settings;
                flags_ |= FABRIC_REPLICATOR_SECURITY;
            }

            static Common::ErrorCode Validate(ReplicatorSettingsUPtr const & object);

            static Common::ErrorCode ReadSettingsFromEndpoint(
                Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
                std::wstring & endpointName,
                std::wstring const & hostName,
                std::wstring & endpointAddress,
                std::wstring & certificateName);

            static Common::ErrorCode GetEndpointResourceFromManifest(
                Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
                std::wstring & endpointName,
                Common::Win32ULong & port,
                std::wstring & certificateName);

            static Common::ErrorCode ReadFromConfigurationPackage(
                Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
                Common::ComPointer<IFabricConfigurationPackage> configPackageCPtr,
                std::wstring const & sectionName,
                std::wstring const & hostName,
                std::wstring const & publishHostName,
                ReplicatorSettingsUPtr & output);

            static Common::ErrorCode MoveIfValid(
                ReplicatorSettingsUPtr && toBeValidated,
                ReplicatorSettingsUPtr & output);

            static bool IsPowerOf2(int value) { return 0 == (value & (value-1)); }

            Common::Win32ULong flags_;
            
            Common::TimeSpan retryInterval_;
            Common::TimeSpan batchAckInterval_;
            Common::TimeSpan primaryWaitForPendingQuorumsTimeout_;

            std::wstring replicatorAddress_;
            std::wstring replicatorListenAddress_;
            std::wstring replicatorPublishAddress_;

            bool requireServiceAck_;
            bool secondaryClearAcknowledgedOperations_;
            bool useStreamFaultsAndEndOfStreamOperationAck_;

            int64 initialReplicationQueueSize_;
            int64 maxReplicationQueueSize_;
            int64 initialCopyQueueSize_;
            int64 maxCopyQueueSize_;
            int64 maxReplicationQueueMemorySize_;
            int64 maxReplicationMessageSize_;
            int64 initialPrimaryReplicationQueueSize_;
            int64 maxPrimaryReplicationQueueSize_;
            int64 maxPrimaryReplicationQueueMemorySize_;
            int64 initialSecondaryReplicationQueueSize_;
            int64 maxSecondaryReplicationQueueSize_;
            int64 maxSecondaryReplicationQueueMemorySize_;
            
            Transport::SecuritySettings securitySettings_;
        };
    }
}
