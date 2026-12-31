// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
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
                /* [in] */ Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
                /* [in] */ std::wstring const & configurationPackageName,
                /* [in] */ std::wstring const & sectionName,
                /* [in] */ std::wstring const & hostName,
                /* [in] */ std::wstring const & publishHostName,
                /* [out] */ IFabricReplicatorSettingsResult ** replicatorSettings);

             // Used by internal services that load replicator settings from the config
            static Common::ErrorCode FromConfig(
                /* [in] */ REConfigBase const& reConfig,
                /* [in] */ std::wstring const& replicatorAddress,
                /* [in] */ std::wstring const& replicatorListenAddress,
                /* [in] */ std::wstring const& replicatorPublishAddress,
                /* [in] */ Transport::SecuritySettings const& securitySettings,
                /* [out] */ ReplicatorSettingsUPtr & output);

            static Common::ErrorCode FromPublicApi(
                /* [in] */ FABRIC_REPLICATOR_SETTINGS const& replicatorSettings,
                /* [out] */ ReplicatorSettingsUPtr & output);

            // Primarily Used during UpdateReplicatorSettings call of internal components which allows for only changes in the security settings
            static Common::ErrorCode FromSecuritySettings(
                /* [in] */ Transport::SecuritySettings const& securitySettings,
                /* [out] */ ReplicatorSettingsUPtr & output);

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
                /* [in] */ Common::ScopedHeap & heap,
                /* [out] */ FABRIC_REPLICATOR_SETTINGS & replicatorSettings) const;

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
                /* [in] */ Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
                /* [in] */ std::wstring & endpointName,
                /* [in] */ std::wstring const & hostName,
                /* [out] */ std::wstring & endpointAddress,
                /* [out] */ std::wstring & certificateName);

            static Common::ErrorCode GetEndpointResourceFromManifest(
                /* [in] */ Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
                /* [in] */ std::wstring & endpointName,
                /* [out] */ Common::Win32ULong & port,
                /* [out] */ std::wstring & certificateName);

            static Common::ErrorCode ReadFromConfigurationPackage(
                /* [in] */ Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
                /* [in] */ Common::ComPointer<IFabricConfigurationPackage> configPackageCPtr,
                /* [in] */ std::wstring const & sectionName,
                /* [in] */ std::wstring const & hostName,
                /* [in] */ std::wstring const & publishHostName,
                /* [out] */ ReplicatorSettingsUPtr & output);

            static Common::ErrorCode MoveIfValid(
                /* [in] */ ReplicatorSettingsUPtr && toBeValidated,
                /* [out] */ ReplicatorSettingsUPtr & output);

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

            std::int64_t initialReplicationQueueSize_;
            std::int64_t maxReplicationQueueSize_;
            std::int64_t initialCopyQueueSize_;
            std::int64_t maxCopyQueueSize_;
            std::int64_t maxReplicationQueueMemorySize_;
            std::int64_t maxReplicationMessageSize_;
            std::int64_t initialPrimaryReplicationQueueSize_;
            std::int64_t maxPrimaryReplicationQueueSize_;
            std::int64_t maxPrimaryReplicationQueueMemorySize_;
            std::int64_t initialSecondaryReplicationQueueSize_;
            std::int64_t maxSecondaryReplicationQueueSize_;
            std::int64_t maxSecondaryReplicationQueueMemorySize_;
            
            Transport::SecuritySettings securitySettings_;
        };
    }
}
