// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Common/Guid.h"
#include "Common/TextTraceComponent.h"
#include "Common/SecureString.h"
#include "Common/ReferencePointer.h"
#include "Common/ReferenceArray.h"
#include "Common/ScopedHeap.h"
#include "ServiceGroup.Public.h"
#include "ServiceModel/transport/SecuritySettings.h"

namespace ServiceGroup
{
    //
    // Names for ReplicatorSettings config parameters
    //
    namespace ReplicatorSettingsNames
    {
        // name of the config section containing the replicator settings
        std::wstring const ReplicatorSettings = L"ReplicatorSettings";

        std::wstring const RetryIntervalMilliseconds = L"RetryIntervalMilliseconds";
        std::wstring const BatchAcknowledgementIntervalMilliseconds = L"BatchAcknowledgementIntervalMilliseconds";
        std::wstring const ReplicatorEndpoint = L"ReplicatorEndpoint";
        std::wstring const RequireServiceAck = L"RequireServiceAck";
        std::wstring const InitialReplicationQueueSize = L"InitialReplicationQueueSize";
        std::wstring const MaxReplicationQueueSize = L"MaxReplicationQueueSize";
        std::wstring const InitialCopyQueueSize = L"InitialCopyQueueSize";
        std::wstring const MaxCopyQueueSize = L"MaxCopyQueueSize";
        std::wstring const SecondaryClearAcknowledgedOperations = L"SecondaryClearAcknowledgedOperations";
        std::wstring const MaxReplicationQueueMemorySize = L"MaxReplicationQueueMemorySize";
        std::wstring const MaxReplicationMessageSize = L"MaxReplicationMessageSize"; 
        std::wstring const InitialSecondaryReplicationQueueSize = L"InitialSecondaryReplicationQueueSize";
        std::wstring const MaxSecondaryReplicationQueueSize = L"MaxSecondaryReplicationQueueSize";
        std::wstring const MaxSecondaryReplicationQueueMemorySize = L"MaxSecondaryReplicationQueueMemorySize";
        std::wstring const InitialPrimaryReplicationQueueSize = L"InitialPrimaryReplicationQueueSize";
        std::wstring const MaxPrimaryReplicationQueueSize = L"MaxPrimaryReplicationQueueSize";
        std::wstring const MaxPrimaryReplicationQueueMemorySize = L"MaxPrimaryReplicationQueueMemorySize";
        std::wstring const UseStreamFaultsAndEndOfStreamOperationAck = L"UseStreamFaultsAndEndOfStreamOperationAck";
        std::wstring const PrimaryWaitForPedingQuorumsTimeoutMilliseconds = L"PrimaryWaitForPedingQuorumsTimeoutMilliseconds";

        std::wstring const SecurityCredentials = L"SecurityCredentials";

        std::wstring const CredentialType = L"CredentialType";

        std::wstring const AllowedCommonNames = L"AllowedCommonNames";
        std::wstring const IssuerThumbprints = L"IssuerThumbprints";
        std::wstring const RemoteCertThumbprints = L"RemoteCertThumbprints";
        std::wstring const FindType = L"FindType";
        std::wstring const FindValue = L"FindValue";
        std::wstring const FindValueSecondary = L"FindValueSecondary";
        std::wstring const StoreLocation = L"StoreLocation";
        std::wstring const StoreName = L"StoreName";
        std::wstring const ProtectionLevel = L"ProtectionLevel";
        std::wstring const ApplicationIssuerStorePrefix = L"ApplicationIssuerStore/";

        // Kerberos transport security settings:
        std::wstring const ServicePrincipalName = L"ServicePrincipalName"; // Service principal name of all replication listeners for this service group
        std::wstring const WindowsIdentities = L"WindowsIdentities"; // Used to authorize incoming replication connections for this service group
    }

    namespace ReplicatorSettingsConstants
    {
        std::wstring const EndpointType = L"Internal";
        std::wstring const ProtocolScheme = L"tcp";
    }

    class ReplicatorSettings : public Common::TextTraceComponent<Common::TraceTaskCodes::ServiceGroupStateful>
    {
    public:

        ReplicatorSettings(const Common::Guid & partitionId);

        HRESULT ReadFromConfigurationPackage(/* [in] */ IFabricConfigurationPackage * configPackage, /* [in] */ IFabricCodePackageActivationContext * activationContext);

        FABRIC_REPLICATOR_SETTINGS* GetRawPointer();

        void WriteTo(/* [in] */ Common::TextWriter & w) const;
        
    private:

        void ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_REPLICATOR_SETTINGS & replicatorSettings);

        Common::ErrorCode ReadSettingsValue(
            /* [in] */ IFabricConfigurationPackage * configPackage,
            /* [in] */ std::wstring const & name,
            /* [out] */ std::wstring & value,
            /* [out] */ bool & hasValue);

        Common::ErrorCode ReadSettingsValue(
            /* [in] */ IFabricConfigurationPackage * configPackage,
            /* [in] */ std::wstring const & name,
            /* [out] */ std::uint32_t & value,
            /* [out] */ bool & hasValue);

        Common::ErrorCode ReadSettingsValue(
            /* [in] */ IFabricConfigurationPackage * configPackage,
            /* [in] */ std::wstring const & name,
            /* [out] */ BOOLEAN & value,
            /* [out] */ bool & hasValue);

        Common::ErrorCode ReadSettingsValue(
            /* [in] */ IFabricConfigurationPackage2 * configPackage,
            /* [in] */ std::wstring const & paramPrefix,
            /* [out] */ std::map<std::wstring, std::wstring> & values,
            /* [out] */ bool & hasValue);

        Common::ErrorCode ReadSettingsFromEndpoint(
            /* [in] */ IFabricCodePackageActivationContext * activationContext,
            /* [in] */ std::wstring & endpointName,
            /* [out] */ std::wstring & endpointAddress,
            /* [out] */ std::wstring & certificateName);

        Common::ErrorCode GetEndpointResourceFromManifest(
            /* [in] */ IFabricCodePackageActivationContext * activationContext,
            /* [in] */ std::wstring & endpointName,
            /* [out] */ std::uint16_t & port,
            /* [out] */ std::wstring & certificateName);

        std::uint32_t flags_;
        std::uint32_t retryIntervalMilliseconds_;
        std::uint32_t batchAcknowledgementIntervalMilliseconds_;
        std::wstring replicatorAddress_;
        std::wstring replicatorListenAddress_;
        std::wstring replicatorPublishAddress_;
        BOOLEAN requireServiceAck_;
        std::uint32_t initialReplicationQueueSize_;
        std::uint32_t maxReplicationQueueSize_;
        std::uint32_t initialSecondaryReplicationQueueSize_;
        std::uint32_t initialPrimaryReplicationQueueSize_;
        std::uint32_t maxReplicationQueueMemorySize_;
        std::uint32_t maxSecondaryReplicationQueueSize_;
        std::uint32_t maxPrimaryReplicationQueueSize_;
        std::uint32_t maxSecondaryReplicationQueueMemorySize_;
        std::uint32_t maxPrimaryReplicationQueueMemorySize_;
        std::uint32_t initialCopyQueueSize_;
        std::uint32_t maxCopyQueueSize_;
        BOOLEAN secondaryClearAcknowledgedOperations_;
        std::uint32_t maxReplicationMessageSize_;
        BOOLEAN useStreamFaultsAndEndOfStreamOperationAck_;
        std::uint32_t primaryWaitForPendingQuorumsTimeoutMilliseconds_;
        
        Transport::SecuritySettings securitySettings_;

        Common::ScopedHeap heap_;
        Common::ReferencePointer<FABRIC_REPLICATOR_SETTINGS> settings_;
        Common::ReferencePointer<FABRIC_REPLICATOR_SETTINGS_EX1> ex1Settings_;
        Common::ReferencePointer<FABRIC_REPLICATOR_SETTINGS_EX2> ex2Settings_;
        Common::ReferencePointer<FABRIC_REPLICATOR_SETTINGS_EX3> ex3Settings_;
        Common::ReferencePointer<FABRIC_REPLICATOR_SETTINGS_EX4> ex4Settings_;

        // used for tracing
        const Common::Guid partitionId_;
    };
}
