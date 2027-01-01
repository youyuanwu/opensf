// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <atomic>
#include <cstdint>
#include "Common/ComponentRoot.h"
#include "Common/Endpoint.h"
#include "Common/Event.h"
#include "Common/FabricComponent.h"
#include "Common/Global.h"
#include "Common/RootedObject.h"
#include "Common/TextTraceComponent.h"
#include "Common/Timer.h"
#include "ServiceModel/transport/SecuritySettings.h"
#include "Transport/TcpTransportUtility.h"
#include "Transport/TransportFwd.h"
#if defined(PLATFORM_UNIX)
import opensf.lease.types;
#else
#include <schannel.h>
#include "Lease/inc/public/leaselayerinc.h"
#endif
#include "LeaseAgentInstance.h"

// TODO: LeaseAgent and LeasePartner Source Code will be moving to ~src\Lease\Api directory later.

namespace LeaseWrapper
{
    class ILeasingApplication
    {

    public:

        ILeasingApplication( bool supportArbitrate = false ):
            supportArbitrate_ ( supportArbitrate )
        {
        }

        virtual ~ILeasingApplication()
        {
        }

        virtual void OnLeaseFailed() = 0;
        virtual void OnRemoteLeasingApplicationFailed( std::wstring const & id ) = 0;
        virtual void Arbitrate(
            LeaseAgentInstance const & local,
            Common::TimeSpan localTTL,
            LeaseAgentInstance const & remote,
            Common::TimeSpan remoteTTL,
            std::uint16_t remoteVersion,
            std::int64_t monitorLeaseInstance,
            std::int64_t subjectLeaseInstance,
            std::int32_t remoteArbitrationDurationUpperBound) = 0;

    private:
        bool supportArbitrate_;

    };

    struct LeaseAgentConfiguration
    {
    public:
        LeaseAgentConfiguration();

        LeaseAgentConfiguration(
            std::wstring const & leasingApplicationId,
            std::wstring const & localLeaseAddress, 
            bool enableArbitrate = false);

        LeaseAgentConfiguration(LeaseAgentConfiguration const & rhs);

        std::wstring leasingApplicationId_; // The ID of this Lease Agent that would be registered with the Lease Layer
        std::wstring localLeaseAddress_; // The socket address at which the listener for the lease agent is listening.
        Common::TimeSpan leaseSuspendTimeout_; // Short arbitration timeout
        Common::TimeSpan arbitrationTimeout_; // Long arbitration timeout
        int leaseRetryCount_; // Number of renew times in a lease duration
        int LeaseRenewBeginRatio_; // Starting point of lease retry; calculated as (lease duration / #)
        Common::TimeSpan leasingAppExpiryTimeout_; // remaining lease TTL defined in federation config
        bool arbitrationEnabled_; // Arbitration is now optional; This flag indicates whether or not to support it;
        Common::TimeSpan MaxIndirectLeaseTimeout_; // Upper limit that lease renewed by indirect lease
    };

#ifndef PLATFORM_UNIX
    struct LeaseCertHashStore
    {
        BYTE ShaHash[20];
        WCHAR pwszStoreName[SCH_CRED_MAX_STORE_NAME_SIZE];
    };
#endif

    class LeasePartner;
    typedef std::shared_ptr<LeasePartner> LeasePartnerSPtr;

    class LeaseAgent: public Common::RootedObject, public Common::FabricComponent, public Common::TextTraceComponent<Common::TraceTaskCodes::LeaseAgent>
    {
    public:
        LeaseAgent(Common::ComponentRoot const & root, ILeasingApplication & leasingApp, LeaseAgentConfiguration const & leaseAgentConfig, Transport::SecuritySettings const& securitySettings);

        ~LeaseAgent()     { }

#if !defined(PLATFORM_UNIX)
        static DWORD LoadRemoteCertificate(DWORD cbCertificate, PBYTE pbCertificate, PCCERT_CONTEXT *ppCertContext);
#endif
        static void SetHealthReportCallback(std::function<void(int, std::wstring const &, std::wstring const &)> & callback);
#if !defined(PLATFORM_UNIX)
        static void InvokeHealthReportCallback(int reportCode, LPCWSTR dynamicProperty, LPCWSTR extraDescription);
#endif

        Common::ErrorCode OnOpen();
        Common::ErrorCode OnClose();
        void OnAbort();
        Common::ErrorCode Restart(std::wstring const & newLeasingApplicationId);

        __declspec (property(get=getInstanceId)) std::int64_t InstanceId;
        std::int64_t getInstanceId() const { return instanceId_; }

        Common::ErrorCode SetSecurity(Transport::SecuritySettings const & securitySettings);

        /* [success(return)] */ static bool InitializeListenEndpoint(
            /* [in][out][optional] */ LeaseAgent* leaseAgent,
            std::wstring const & localLeaseAddress,
            /* [out] */ TRANSPORT_LISTEN_ENDPOINT & endPoint);

        /* [success(return)] */ bool InitializeListenEndpoint(std::wstring const & localLeaseAddress, /* [out] */ TRANSPORT_LISTEN_ENDPOINT & endPoint);

        /* [success(return)] */ static bool TryGetLeaseMilliseconds(Common::TimeSpan duration, /* [out] */ std::int32_t & milliseconds);
        /* [success(return)] */ bool InitializeLeaseConfigDurations(/* [out] */ LEASE_CONFIG_DURATIONS & durations);

        //
        // Operations
        //

        // Sync - Don't wait for Establish Reply
        void Establish(
            std::wstring const & remoteLeasingApplicationId,
            std::wstring const & remoteFaultDomain,
            std::wstring const & remoteLeaseAddress, 
            std::int64_t remoteLeaseAgentInstanceId,
            LEASE_DURATION_TYPE leaseTimeoutType);

        // Async Op
        Common::AsyncOperationSPtr BeginEstablish(
            std::wstring const & remoteLeasingApplicationId,
            std::wstring const & remoteFaultDomain,
            std::wstring const & remoteLeaseAgentAddress,
            std::int64_t remoteLeaseAgentInstanceId,
            LEASE_DURATION_TYPE leaseTimeoutType,
            Common::TimeSpan timeout,
            Common::AsyncCallback const & callback, 
            Common::AsyncOperationSPtr const & context);

        static Common::ErrorCode EndEstablish(/* [in] */ Common::AsyncOperationSPtr const & operation);

        void Terminate(std::wstring const & remoteLeasingApplicationId);

        bool GetLeasingApplicationExpirationTime(std::int32_t & milliseconds, std::int64_t & kernelCurrentTime) const;
        bool GetLeasingApplicationExpirationTimeFromIPC(std::int32_t & milliseconds, std::int64_t & kernelCurrentTime) const;
        static bool GetLeasingApplicationExpirationTime(HANDLE appHandle, std::int32_t & milliseconds, std::int64_t & kernelCurrentTime);
        bool SetGlobalLeaseExpirationTime(std::int64_t expireTime);

        BOOL GetRemoteLeaseExpirationTime(std::wstring const & remoteLeasingApplicationId, Common::StopwatchTime & monitorExpireTime, Common::StopwatchTime & subjectExpireTime);

        //
        // Callbacks from the driver.
        //
        void OnLeaseFailed();
        void OnRemoteLeasingApplicationFailed( std::wstring const & remoteLeasingApplicationId );
        void OnLeaseEstablished( std::wstring remoteLeasingApplicationId, HANDLE leaseHandle);
        void OnCompleteRemoteCertificateVerification(DWORD cbCertificate, PBYTE pbCertificate, PVOID RemoteCertVerifyCallbackOperation);
        void Arbitrate(
            HANDLE appHandle,
            std::int64_t localInstance,
            std::int32_t localTTL,
            std::wstring const & remoteLeaseAddress,
            std::int64_t remoteInstance,
            std::int32_t remoteTTL,
            std::uint16_t remoteVersion,
            std::int64_t monitorLeaseInstance,
            std::int64_t subjectLeaseInstance,
            std::int32_t remoteArbitrationDurationUpperBound);

        void RetryEstablish(LeasePartnerSPtr const & leaseParnter, LEASE_DURATION_TYPE leaseTimeoutType);

        void CompleteArbitrationSuccessProcessing(LONGLONG localInstance, /* [in] */ LPCWSTR remoteLeaseAddress, LONGLONG remoteInstance, Common::TimeSpan localTTL, Common::TimeSpan remoteTTL, BOOL isDelayed);
        // Chl = caller holding lock

        BOOL CompleteRemoteCertificateVerification(PVOID RemoteCertVerifyCallbackOperation, NTSTATUS verifyResult);
#if !defined(PLATFORM_UNIX)
        BOOL UpdateLeaseGlobalConfig();
#endif

        BOOL UpdateLeaseDuration();

        __declspec (property(get=getIsLeaseExpired)) bool IsLeaseExpired;
        bool getIsLeaseExpired();
        __declspec(property(get=get_LeaseHandle)) HANDLE LeaseHandle;
        HANDLE get_LeaseHandle() const { return appHandle_; }

        bool IsDummyLeaseDriverEnabled() const
        {
            return dummyLeaseDriverEnabled_;
        }

        Common::TimeSpan LeaseDuration() const;

        Common::TimeSpan LeaseSuspendTimeout() const
        {
            return leaseAgentConfig_.leaseSuspendTimeout_;
        }

        Common::TimeSpan ArbitrationTimeout() const
        {
            return leaseAgentConfig_.arbitrationTimeout_;
        }

        Common::ComponentRootSPtr const & GetOwner() { return pRoot_; }

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;

    private:
        typedef std::map<std::wstring, LeasePartnerSPtr> LeasePartnerMap;

        void Cleanup(bool isDelayed);
        HANDLE InternalClose();

        bool InitializeCertHashStore(Transport::SecuritySettings const & securitySettings);
        Transport::TransportSecuritySPtr LeaseSecurity();

        LeasePartner* GetLeasePartnerByAddress(std::wstring const & remoteLeaseAddress);

        // Wrappers around lease functions to call dummy or real lease agents dependign upon config.
        HANDLE RegisterLeasingApplication(Transport::SecuritySettings const & securitySettings);
        void UnregisterLeasingApplication(HANDLE handle, std::wstring const & leasingApplicationId, BOOL isDelayed);
        BOOL CompleteArbitrationSuccessProcessing(HANDLE appHandle, std::int64_t localInstance, /* [in] */ LPCWSTR remoteLeaseAddress, std::int64_t remoteInstance, std::int32_t localTTL, std::int32_t remoteTTL, BOOL isDelayed);

        // For security
        BOOL UpdateCertificate();
        BOOL SetSecurityDescriptor();

        void TryStartHeartbeat();
        void StopHeartbeat();

        // Corresponding to the Owner of this Lease Agent
        LeaseAgentConfiguration leaseAgentConfig_;
        ILeasingApplication & leasingApp_; // Owner; The Leasing Application to which this agent belongs.
        Common::ComponentRootSPtr pRoot_; // Required for controling the life-time of Leasing Application

        // Lease Agent functionality
        HANDLE appHandle_; // The handle to the drivers datastructure for this site.
        HANDLE leaseAgentHandle_; // The handle to the drivers lease agent for this site.
        std::int64_t instanceId_; // Instance of kernel lease agent.
        mutable std::atomic_bool calledFromIPC_; // Ever called from IPC.
        std::atomic<std::int64_t> expiryTime_; // The expiry time for this lease agent and hence this site node.
        Common::RwLock leaseAgentLock_; // Lock for ensuring serialization of data structure operations.
        static Common::Global<Common::RwLock> healthReportGlobalLock_;

        // Data-Structures
        LeasePartnerMap leases_; // The state of the various leases held by this agent

        bool dummyLeaseDriverEnabled_; // Dummy IOCTLs or Lease Driver IOCTLs

        Transport::ResolveOptions::Enum addressResolveType_;

        // Security
        Transport::SecuritySettings initialSecuritySetting_;
        Common::RwLock leaseSecurityLock_;
        Transport::TransportSecuritySPtr leaseSecurity_;

#ifndef PLATFORM_UNIX
        LeaseCertHashStore certHash_;
#endif

        Common::HHandler leaseDurationChangeHandler_;
        Common::HHandler leaseDurationAcrossFDChangeHandler_;
        Common::HHandler unresponsiveDurationChangeHandler_;
#if !defined(PLATFORM_UNIX)
        Common::HHandler maintenanceIntervalChangeHandler_;
        Common::HHandler processAssertExitTimeoutChangeHandler_;
        Common::HHandler delayLeaseAgentCloseIntervalChangeHandler_;
        Common::TimerSPtr heartbeatTimer_; // Timer for disk probing
#endif
        static std::function<void(int, std::wstring const &, std::wstring const &)> healthReportCallback_;
    };
}
