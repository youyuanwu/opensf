// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "LeaseAgent/LeaseAgent.h"
#include <kstatus.h>
#include "Common/CompletedAsyncOperation.h"
#include "Common/SecurityConfig.h"
#include "Common/Stopwatch.h"
#include "Common/Threadpool.h"
#include "LeaseAgent/DummyLeaseDriver.h"
#include "LeaseAgent/LeaseConfig.h"
#include "LeaseAgent/LeasePartner.h"
#include "ServiceModel/federation/NodeId.h"
#include "Federation/FederationConfig.h"
#include "Transport/SecurityUtil.h"
#include "Transport/TransportConfig.h"
#include "Transport/TransportSecurityTypes.h"

import std;
import opensf.os.error;
import opensf.common.tracing;
import opensf.lease.events;
import opensf.lease.api;
import opensf.win32.errors;
import opensf.win32.records;

using namespace Transport;
using namespace Common;
using namespace LeaseWrapper;

StringLiteral const TraceState("State");
StringLiteral const TraceTTL("TTL");
StringLiteral const TraceReport("Report");
StringLiteral const TraceArbitration("Arbitration");
StringLiteral const TraceCertVerify("RemoteCertVerify");
StringLiteral const TraceSecSettings("SecuritySettings");

namespace
{
    bool CopyEndpointField(std::span<wchar_t> field, std::wstring_view value)
    {
        if (value.size() >= field.size() || value.contains(L'\0')) return false;
        std::ranges::copy(value, field.begin());
        field[value.size()] = L'\0';
        return true;
    }
}

#pragma region Callbacks
void __cdecl OnLeaseEstablished( /* [in] */ HANDLE leaseHandle, /* [in] */ LPCWSTR remoteLeasingApplicationId, /* [in] */ PVOID context )
{
    if (context != NULL)
    {
        LeaseAgent *la = (LeaseAgent *) context;
        la->OnLeaseEstablished( remoteLeasingApplicationId, leaseHandle);
    }
}

void __cdecl OnLeaseFailed( /* [in] */ PVOID context )
{
    if (context != NULL)
    {
        LeaseAgent *la = (LeaseAgent *) context;
        la->OnLeaseFailed();
    }
}

void __cdecl OnRemoteLeasingApplicationFailed( /* [in] */ LPCWSTR remoteLeasingApplicationId, /* [in] */ PVOID context)
{
    if (context != NULL)
    {
        LeaseAgent *la = (LeaseAgent *) context;
        la->OnRemoteLeasingApplicationFailed( remoteLeasingApplicationId );
    }
}

void __cdecl Dummy_OnArbitration(
    /* [in] */ HANDLE localApplicationHandle,
    /* [in] */ LONGLONG localInstance,
    /* [in] */ LONG localTTL,
    /* [in] */ LPCWSTR remoteSocketAddress,
    /* [in] */ LONGLONG remoteInstance,
    /* [in] */ LONG remoteTTL,
    /* [in] */ PVOID context)
{
    if (context != NULL)
    {
        LeaseAgent *la = (LeaseAgent *) context;
        la->Arbitrate(localApplicationHandle, localInstance, localTTL, remoteSocketAddress, remoteInstance, remoteTTL, 0, 0, 0, 0);
    }
}

void __cdecl OnArbitration(
    /* [in] */ HANDLE localApplicationHandle,
    /* [in] */ LONGLONG localInstance,
    /* [in] */ LONG localTTL,
    /* [in] */ PTRANSPORT_LISTEN_ENDPOINT remoteSocketAddress,
    /* [in] */ LONGLONG remoteInstance,
    /* [in] */ LONG remoteTTL,
    /* [in] */ USHORT remoteVersion,
    /* [in] */ LONGLONG monitorLeaseInstance,
    /* [in] */ LONGLONG subjectLeaseInstance,
    /* [in] */ LONG remoteArbitrationDurationUpperBound,
    /* [in] */ LPCWSTR RemoteLeasingApplicationIdentifier,
    /* [in] */ PVOID context)
{
    RemoteLeasingApplicationIdentifier; //TODO value is unused

    if (context != NULL)
    {
        std::wstring remoteLeaseAddress = wformatString("{0}:{1}", remoteSocketAddress->Address, remoteSocketAddress->Port);

        LeaseAgent *la = (LeaseAgent *) context;
        la->Arbitrate(localApplicationHandle, localInstance, localTTL, remoteLeaseAddress, remoteInstance, remoteTTL, remoteVersion, monitorLeaseInstance, subjectLeaseInstance, remoteArbitrationDurationUpperBound);
    }
}

#ifndef PLATFORM_UNIX
void __cdecl OnRemoteCertificateVerify(
    DWORD cbCertificate,
    PBYTE pbCertificate,
    PVOID certVerifyCallbackOperation,
    PVOID context )
{

    if (context != NULL)
    {
        LeaseAgent *la = (LeaseAgent *) context;
        la->OnCompleteRemoteCertificateVerification(cbCertificate, pbCertificate, certVerifyCallbackOperation);
    }

}

void __cdecl OnHealthReport(
    int reportCode,
    LPCWSTR dynamicProperty,
    LPCWSTR extraDescription,
    PVOID context)
{
    static_cast<void>(context);
    LeaseAgent::InvokeHealthReportCallback(reportCode, dynamicProperty, extraDescription);
}
#endif

#pragma endregion 

#pragma region Lease Driver Wrapper Functions


LeaseAgentConfiguration::LeaseAgentConfiguration(
    std::wstring const & leasingApplicationId,
    std::wstring const & localLeaseAddress, 
    bool enableArbitrate)
    :
    leasingApplicationId_(leasingApplicationId),
    localLeaseAddress_(localLeaseAddress),
    arbitrationEnabled_(enableArbitrate)
{
    Federation::FederationConfig & config = Federation::FederationConfig::GetConfig();

    leaseSuspendTimeout_ = config.LeaseSuspendTimeout;
    arbitrationTimeout_ = config.ArbitrationTimeout;
    leaseRetryCount_ = config.LeaseRetryCount;
    LeaseRenewBeginRatio_  = config.LeaseRenewBeginRatio;
    leasingAppExpiryTimeout_ = config.ApplicationLeaseDuration;
    MaxIndirectLeaseTimeout_ = config.MaxConsecutiveIndirectLeaseDuration;
}

LeaseAgentConfiguration::LeaseAgentConfiguration(LeaseAgentConfiguration const & rhs)
    :
    leasingApplicationId_(rhs.leasingApplicationId_),
    localLeaseAddress_(rhs.localLeaseAddress_),
    leaseSuspendTimeout_(rhs.leaseSuspendTimeout_),
    arbitrationTimeout_(rhs.arbitrationTimeout_),
    leaseRetryCount_(rhs.leaseRetryCount_),
    LeaseRenewBeginRatio_(rhs.LeaseRenewBeginRatio_),
    leasingAppExpiryTimeout_(rhs.leasingAppExpiryTimeout_),
    arbitrationEnabled_(rhs.arbitrationEnabled_),
    MaxIndirectLeaseTimeout_(rhs.MaxIndirectLeaseTimeout_)
{
}

std::function<void(int, std::wstring const &, std::wstring const &)> LeaseAgent::healthReportCallback_;
Common::Global<Common::RwLock> LeaseAgent::healthReportGlobalLock_ = Common::make_global<Common::RwLock>();

TimeSpan LeaseAgent::LeaseDuration() const
{
    return Federation::FederationConfig::GetConfig().LeaseDuration;
}

bool LeaseAgent::TryGetLeaseMilliseconds(TimeSpan duration, std::int32_t & milliseconds)
{
    auto const value = duration == TimeSpan::MaxValue ? opensf::lease::MaxLong : duration.TotalMilliseconds();
    if (!std::in_range<std::int32_t>(value))
    {
        opensf::os::set_last_error(opensf::win32::InvalidParameter);
        return false;
    }

    milliseconds = static_cast<std::int32_t>(value);
    return true;
}

static bool TrySetDriverDuration(TimeSpan duration, LONG & field)
{
    std::int32_t milliseconds;
    if (!LeaseAgent::TryGetLeaseMilliseconds(duration, milliseconds)) return false;
    field = milliseconds;
    return true;
}

HANDLE LeaseAgent::RegisterLeasingApplication(SecuritySettings const & securitySettings)
{
    LEASE_CONFIG_DURATIONS leaseConfigDurations;
    std::int32_t leaseSuspendTimeout, arbitrationTimeout;
    if (!InitializeLeaseConfigDurations(leaseConfigDurations) ||
        !TryGetLeaseMilliseconds(leaseAgentConfig_.leaseSuspendTimeout_, leaseSuspendTimeout) ||
        !TryGetLeaseMilliseconds(leaseAgentConfig_.arbitrationTimeout_, arbitrationTimeout))
    {
        return nullptr;
    }
    std::int32_t const numberOfLeaseRetry = leaseAgentConfig_.leaseRetryCount_;

    if ( dummyLeaseDriverEnabled_ )
    {
        return ::Dummy_RegisterLeasingApplication(
            leaseAgentConfig_.localLeaseAddress_.c_str(),
            leaseAgentConfig_.leasingApplicationId_.c_str(),
            &leaseConfigDurations,
            leaseSuspendTimeout,
            arbitrationTimeout,
            numberOfLeaseRetry,
            ::OnLeaseFailed,
            ::OnRemoteLeasingApplicationFailed,
            leaseAgentConfig_.arbitrationEnabled_ ? Dummy_OnArbitration : NULL,
            ::OnLeaseEstablished,
            this,
            &instanceId_);
    }

    std::int32_t const startOfLeaseRetry = leaseAgentConfig_.LeaseRenewBeginRatio_;
    std::int32_t leasingAppExpiryTimeout;
    if (!TryGetLeaseMilliseconds(leaseAgentConfig_.leasingAppExpiryTimeout_, leasingAppExpiryTimeout)) return nullptr;

    TRANSPORT_LISTEN_ENDPOINT ListenEndPoint = {};
    if (!InitializeListenEndpoint(leaseAgentConfig_.localLeaseAddress_, ListenEndPoint))
    {
        return NULL;
    }

#ifdef PLATFORM_UNIX
    return ::RegisterLeasingApplication(
        &ListenEndPoint,
        leaseAgentConfig_.leasingApplicationId_.c_str(),
        &leaseConfigDurations,
        leaseSuspendTimeout,
        arbitrationTimeout,
        numberOfLeaseRetry,
        startOfLeaseRetry,
        &securitySettings,
        leasingAppExpiryTimeout,
        ::OnLeaseFailed,
        ::OnRemoteLeasingApplicationFailed,
        leaseAgentConfig_.arbitrationEnabled_ ? ::OnArbitration : NULL,
        ::OnLeaseEstablished,
        this,
        &instanceId_,
        &leaseAgentHandle_);
#else
    std::int32_t sessionExpiration;
    if (!TryGetLeaseMilliseconds(SecurityConfig::GetConfig().SessionExpiration, sessionExpiration)) return nullptr;
    return ::RegisterLeasingApplication(
        &ListenEndPoint,
        leaseAgentConfig_.leasingApplicationId_.c_str(),
        &leaseConfigDurations,
        leaseSuspendTimeout,
        arbitrationTimeout,
        numberOfLeaseRetry,
        startOfLeaseRetry,
        securitySettings.SecurityProvider(),
        certHash_.ShaHash,
        certHash_.pwszStoreName,
        sessionExpiration,
        leasingAppExpiryTimeout,
        ::OnLeaseFailed,
        ::OnRemoteLeasingApplicationFailed,
        leaseAgentConfig_.arbitrationEnabled_ ? ::OnArbitration : NULL,
        ::OnLeaseEstablished,
        ::OnRemoteCertificateVerify,
        ::OnHealthReport,
        this,
        &instanceId_,
        &leaseAgentHandle_);
#endif
}

void LeaseAgent::UnregisterLeasingApplication(HANDLE handle, std::wstring const & leasingApplicationId, BOOL isDelayed)
{
    if ( !dummyLeaseDriverEnabled_ )
    {
        if (!::UnregisterLeasingApplication(handle, isDelayed))
        {
            auto const errorCode = opensf::os::last_error();
            WriteWarning(TraceState,
                "{0}@{1} failed to unregister handle {2} with error: {3}",
                leasingApplicationId, leaseAgentConfig_.localLeaseAddress_,
                handle, errorCode);
            // Ignore Error during Unregistering
        }
    }
    else
    {
        ::Dummy_UnregisterLeasingApplication(handle);
    }

    WriteInfo(TraceState, "Lease agent {0}@{1} unregistered",
        leasingApplicationId, leaseAgentConfig_.localLeaseAddress_);
}

static bool ReadLeaseExpiration(
    HANDLE appHandle,
    bool useDummyDriver,
    bool calledFromIPC,
    std::int32_t & milliseconds,
    std::int64_t & kernelCurrentTime)
{
    std::int32_t requestTTL = opensf::lease::MaxLong;
    if (!useDummyDriver && !calledFromIPC &&
        !LeaseAgent::TryGetLeaseMilliseconds(Federation::FederationConfig::GetConfig().ApplicationLeaseDuration, requestTTL))
    {
        return false;
    }

    LONG ttl;
    LONGLONG currentTime;
    auto const success = useDummyDriver
        ? ::Dummy_GetLeasingApplicationExpirationTime(appHandle, &ttl, &currentTime)
        : ::GetLeasingApplicationExpirationTime(appHandle, requestTTL, &ttl, &currentTime);
    if (!success) return false;

    milliseconds = ttl;
    kernelCurrentTime = currentTime;
    return true;
}

bool LeaseAgent::GetLeasingApplicationExpirationTime(std::int32_t & milliseconds, std::int64_t & kernelCurrentTime) const
{
    return ReadLeaseExpiration(appHandle_, dummyLeaseDriverEnabled_, calledFromIPC_, milliseconds, kernelCurrentTime);
}

// ApplicationHostManager -> GetLeasingApplicationExpirationTimeFromIPC, for initial app ttl
// LeaseMonitor ->(IPC) HostingSubsystem -> GetLeasingApplicationExpirationTimeFromIPC
bool LeaseAgent::GetLeasingApplicationExpirationTimeFromIPC(std::int32_t & milliseconds, std::int64_t & kernelCurrentTime) const
{
    calledFromIPC_ = true;
    return GetLeasingApplicationExpirationTime(milliseconds, kernelCurrentTime);
}

bool LeaseAgent::GetLeasingApplicationExpirationTime(HANDLE appHandle, std::int32_t & milliseconds, std::int64_t & kernelCurrentTime)
{
    static bool const useDummyDriver = LeaseConfig::GetConfig().DebugLeaseDriverEnabled;
    return ReadLeaseExpiration(appHandle, useDummyDriver, false, milliseconds, kernelCurrentTime);
}

bool LeaseAgent::SetGlobalLeaseExpirationTime(std::int64_t expireTime)
{
    if ( !dummyLeaseDriverEnabled_ )
    {
        return ::SetGlobalLeaseExpirationTime(appHandle_, expireTime);
    }
    else
    {
        return ::Dummy_SetGlobalLeaseExpirationTime(appHandle_, expireTime);
    }
}

BOOL LeaseAgent::GetRemoteLeaseExpirationTime(std::wstring const & remoteLeasingApplicationId, StopwatchTime & monitorExpireTime, StopwatchTime & subjectExpireTime)
{
    BOOL result;
    LONG monitorTTL = 0;
    LONG subjectTTL = 0;

    StopwatchTime t1 = Stopwatch::Now();

    if (!dummyLeaseDriverEnabled_)
    {
        result = ::GetRemoteLeaseExpirationTime(appHandle_, remoteLeasingApplicationId.c_str(), &monitorTTL, &subjectTTL);
    }
    else
    {
        result = ::Dummy_GetRemoteLeaseExpirationTime(appHandle_, remoteLeasingApplicationId.c_str(), &monitorTTL, &subjectTTL);
    }

    if (result)
    {
        // Use upper bound for monitor side
        StopwatchTime t2 = Stopwatch::Now();
        monitorExpireTime = (monitorTTL == -opensf::lease::MaxLong ? StopwatchTime::Zero : t2 + TimeSpan::FromMilliseconds(monitorTTL) + StopwatchTime::TimerMargin);

        // Use lower bound for subject side
        subjectExpireTime = (subjectTTL == -opensf::lease::MaxLong ? StopwatchTime::Zero : t1 + TimeSpan::FromMilliseconds(subjectTTL) - StopwatchTime::TimerMargin);
    }

    return result;
}

BOOL LeaseAgent::CompleteArbitrationSuccessProcessing(
    HANDLE appHandle,
    std::int64_t localInstance,
    /* [in] */ LPCWSTR remoteLeaseAddress,
    std::int64_t remoteInstance,
    std::int32_t localTTL,
    std::int32_t remoteTTL,
    BOOL isDelayed)
{
    if (dummyLeaseDriverEnabled_)
    {
        return ::Dummy_CompleteArbitrationSuccessProcessing(appHandle, localInstance, remoteLeaseAddress, remoteInstance, localTTL, remoteTTL);
    }

    TRANSPORT_LISTEN_ENDPOINT endPoint = {};
    if (!InitializeListenEndpoint(remoteLeaseAddress, endPoint))
    {
        return false;
    }

    return ::CompleteArbitrationSuccessProcessing(appHandle, localInstance, &endPoint, remoteInstance, localTTL, remoteTTL, isDelayed);
}

#if !defined(PLATFORM_UNIX)
BOOL LeaseAgent::UpdateLeaseGlobalConfig()
{
    if (dummyLeaseDriverEnabled_)
    {
        return false;
    }

    auto & config = Federation::FederationConfig::GetConfig();
    LEASE_GLOBAL_CONFIG leaseGlobalConfig = {};
    if (!TrySetDriverDuration(config.LeaseMaintenanceInterval, leaseGlobalConfig.MaintenanceInterval) ||
        !TrySetDriverDuration(config.ProcessAssertExitTimeout, leaseGlobalConfig.ProcessAssertExitTimeout) ||
        !TrySetDriverDuration(config.DelayLeaseAgentCloseInterval, leaseGlobalConfig.DelayLeaseAgentCloseInterval))
    {
        return false;
    }
    WriteInfo(TraceState, "Lease agent {0} updating global config, maintenanceInterval = {1}, processAssertExitTimeout = {2}, delayLeaseAgentCloseInterval = {3}",
        *this, leaseGlobalConfig.MaintenanceInterval, leaseGlobalConfig.ProcessAssertExitTimeout, leaseGlobalConfig.DelayLeaseAgentCloseInterval);
    return ::UpdateLeaseGlobalConfig(&leaseGlobalConfig);
}
#endif

BOOL LeaseAgent::UpdateLeaseDuration()
{
    if (!dummyLeaseDriverEnabled_ && leaseAgentHandle_)
    {
        LEASE_CONFIG_DURATIONS leaseConfigDurations;
        if (!InitializeLeaseConfigDurations(leaseConfigDurations)) return false;

        return ::UpdateLeaseDuration(leaseAgentHandle_, &leaseConfigDurations);
    }

    return true;
}

BOOL LeaseAgent::CompleteRemoteCertificateVerification(
    PVOID RemoteCertVerifyCallbackOperation,
    NTSTATUS verifyResult
    )
{
    if (::CompleteRemoteCertificateVerification(appHandle_, RemoteCertVerifyCallbackOperation, verifyResult))
    {
        return true;
    }
    else
    {
        auto const errorCode = opensf::os::last_error();

        WriteWarning(TraceState, "lease agent complete remote cert verify failed: operation {0}, verify result {1}, error code {2}", 
            RemoteCertVerifyCallbackOperation, verifyResult, errorCode);

        return false;
    }

}

#pragma endregion

LeaseAgent::LeaseAgent(
    Common::ComponentRoot const & root, 
    ILeasingApplication & leasingApp, 
    LeaseAgentConfiguration const & leaseAgentConfig, 
    Transport::SecuritySettings const& securitySettings)
    :
    RootedObject( root ),
    leasingApp_ ( leasingApp ),
    leaseAgentConfig_( leaseAgentConfig ),
    pRoot_ ( nullptr ),
    appHandle_ ( NULL ),
    leaseAgentHandle_(NULL),
    instanceId_ ( 0 ),
    calledFromIPC_(false),
    expiryTime_ (0),
    dummyLeaseDriverEnabled_(LeaseConfig::GetConfig().DebugLeaseDriverEnabled),
    initialSecuritySetting_(securitySettings),
    addressResolveType_(ResolveOptions::Invalid),
    leaseDurationChangeHandler_(0),
    leaseDurationAcrossFDChangeHandler_(0),
    unresponsiveDurationChangeHandler_(0)
#if !defined(PLATFORM_UNIX)
    , maintenanceIntervalChangeHandler_(0),
    processAssertExitTimeoutChangeHandler_(0),
    delayLeaseAgentCloseIntervalChangeHandler_(0)
#endif
{
#ifndef PLATFORM_UNIX
    if (securitySettings.SecurityProvider() == SecurityProvider::Ssl)
    {
        InitializeCertHashStore(securitySettings);
    }
    else
    {
        memset(certHash_.ShaHash, 0, SHA1_LENGTH);
        certHash_.pwszStoreName[0] = L'\0';
    }
#endif
}

#ifndef PLATFORM_UNIX
bool LeaseAgent::InitializeCertHashStore(SecuritySettings const & securitySettings)
{
    Thumbprint thumbprint;
    auto error = SecurityUtil::GetX509SvrCredThumbprint(
        securitySettings.X509StoreLocation(),
        securitySettings.X509StoreName(),
        securitySettings.X509FindValue(),
        nullptr,
        thumbprint);

    if (!error.IsSuccess())
    {
        WriteError(
            TraceSecSettings,
            "SecurityUtil::GetX509SvrCredThumbprint({0}, {1}, {2}) failed: {3}", 
            securitySettings.X509StoreLocation(),
            securitySettings.X509StoreName(),
            securitySettings.X509FindValue(),
            error);

        memset(certHash_.ShaHash, 0, SHA1_LENGTH);
        certHash_.pwszStoreName[0] = L'\0';

        return false;
    }

    errno_t err;
    err = memcpy_s(certHash_.ShaHash, SHA1_LENGTH, thumbprint.Hash(), SHA1_LENGTH);

    if (err)
    {
        WriteError(TraceSecSettings, "Memory Copy Failed: {0}", err);
        memset(certHash_.ShaHash, 0, SHA1_LENGTH);
        certHash_.pwszStoreName[0] = L'\0';
        return false;
    }

    if (wcsncpy_s(certHash_.pwszStoreName, std::size(certHash_.pwszStoreName), securitySettings.X509StoreName().c_str(), _TRUNCATE) == STRUNCATE)
    {
        WriteError(TraceSecSettings, "wcsncpy_s(certHash_.pwszStoreName, securitySettings.X509StoreName().c_str()) failed");
        return false;
    }

    return true;
}

BOOL LeaseAgent::UpdateCertificate()
{
    if ( !dummyLeaseDriverEnabled_ )
    {
        return ::UpdateCertificate(
            appHandle_,
            certHash_.ShaHash,
            certHash_.pwszStoreName);
    }
    
    return true;
}
#endif

BOOL LeaseAgent::SetSecurityDescriptor()
{
    if ( !dummyLeaseDriverEnabled_ )
    {
        return ::SetListenerSecurityDescriptor(leaseAgentHandle_, leaseSecurity_->ConnectionAuthSecurityDescriptor());
    }

    return true;
}

bool LeaseAgent::InitializeListenEndpoint(
    std::wstring const & leaseAgentAddress,
    TRANSPORT_LISTEN_ENDPOINT & listenEndPoint)
{
    return InitializeListenEndpoint(this, leaseAgentAddress, listenEndPoint);
}

bool LeaseAgent::InitializeListenEndpoint(
    LeaseAgent* leaseAgent,
    std::wstring const & LeaseAgentAddress,
    TRANSPORT_LISTEN_ENDPOINT & listenEndPoint)
{
    WriteInfo(TraceState, "Resolve ListenEndPoint for lease agent: {0}", LeaseAgentAddress);
    if (LeaseAgentAddress.contains(L'\0'))
    {
        opensf::os::set_last_error(opensf::win32::InvalidParameter);
        return false;
    }

    // Set resolve type if necessary
    Transport::ResolveOptions::Enum resolveTypeLocal = ResolveOptions::Invalid;
    Transport::ResolveOptions::Enum & resolveType = leaseAgent? leaseAgent->addressResolveType_ : resolveTypeLocal;
    if (resolveType == ResolveOptions::Invalid)
    {
        // racing here is fine here since addressResolveType_ is an integer
        TransportConfig & transportConfig = TransportConfig::GetConfig();
        if (!ResolveOptions::TryParse(transportConfig.ResolveOption, resolveType))
        {
            WriteError(TraceState, "InitializeResolveType failed as parse the resolve options {0} failed", transportConfig.ResolveOption);
            opensf::os::set_last_error(opensf::win32::InvalidParameter);
            listenEndPoint.ResolveType = AF_UNSPEC;
            return false;
        }
    }

    listenEndPoint.ResolveType = static_cast<std::uint16_t>(resolveType);

    Endpoint endpoint;
    ErrorCode error = TcpTransportUtility::TryParseEndpointString(LeaseAgentAddress, endpoint);
    if (error.IsSuccess())
    {
        endpoint.GetIpString(listenEndPoint.Address);
        listenEndPoint.Port = endpoint.Port;
    }
    else if (error.ToHResult() == opensf::win32::FromWin32(opensf::win32::SocketInvalidArgument))
    {
        // LeaseAgentAddress has hostname
        std::wstring hostname;
        std::uint16_t port;
        if (!TcpTransportUtility::TryParseHostNameAddress(
                LeaseAgentAddress,
                hostname,
                port))
        {
            WriteError(
                TraceState,
                "Failed to parse {0} as lease agent address string",
                LeaseAgentAddress);

            opensf::os::set_last_error(opensf::win32::InvalidParameter);
            return false;
        }

        listenEndPoint.Port = port;

        if (!CopyEndpointField(listenEndPoint.Address, hostname))
        {
            WriteError(TraceState, "Invalid lease hostname: {0}", hostname);
            opensf::os::set_last_error(opensf::win32::InvalidParameter);
            return false;
        }
    }
    else
    {
        WriteError(TraceState, "Encountered unexpected error {0} when parsing {1}", error, LeaseAgentAddress);
        opensf::os::set_last_error(opensf::win32::InvalidParameter);
        return false;
    }

    if (leaseAgent)
    {
        AcquireReadLock lockInScope(leaseAgent->leaseSecurityLock_);
        if (SecurityProvider::IsWindowsProvider(leaseAgent->leaseSecurity_->SecurityProvider))
        {
            if (!CopyEndpointField(listenEndPoint.SspiTarget, SecurityConfig::GetConfig().ClusterSpn))
            {
                WriteError(TraceState, "Invalid ClusterSpn: {0}", SecurityConfig::GetConfig().ClusterSpn);
                opensf::os::set_last_error(opensf::win32::InvalidParameter);
                return false;
            }
        }
    }

    return true;
}

bool LeaseAgent::InitializeLeaseConfigDurations(LEASE_CONFIG_DURATIONS & durations)
{
    auto & config = Federation::FederationConfig::GetConfig();
    return TrySetDriverDuration(config.LeaseDuration, durations.LeaseDuration) &&
        TrySetDriverDuration(config.LeaseDurationAcrossFaultDomain, durations.LeaseDurationAcrossFD) &&
        TrySetDriverDuration(config.UnresponsiveDuration, durations.UnresponsiveDuration) &&
        TrySetDriverDuration(config.MaxConsecutiveIndirectLeaseDuration, durations.MaxIndirectLeaseTimeout);
}

ErrorCode LeaseAgent::Restart(std::wstring const & newLeasingApplicationId)
{
    HANDLE oldHandle;
    std::wstring oldId;
    {
        AcquireExclusiveLock lock(leaseAgentLock_);
        oldId = leaseAgentConfig_.leasingApplicationId_;
        leaseAgentConfig_.leasingApplicationId_ = newLeasingApplicationId;

        oldHandle = InternalClose();
    }

    if (oldHandle)
    {
        UnregisterLeasingApplication(oldHandle, oldId, false);
    }

    return OnOpen();
}

ErrorCode LeaseAgent::OnOpen()
{
    AcquireExclusiveLock lock(leaseAgentLock_);

    if (!leaseSecurity_)
    {
        leaseSecurity_ = std::make_shared<TransportSecurity>();
        auto error = leaseSecurity_->Set(initialSecuritySetting_);
        if (!error.IsSuccess())
        {
            WriteError(
                TraceSecSettings, "Lease agent {0} : failed to apply initial security settings {1} : {2}",
                *this, initialSecuritySetting_, error);
            return error;
        }
    }

    // listen to the lease duration config changes
    auto rootSPtr = Root.shared_from_this();
    leaseDurationChangeHandler_ = Federation::FederationConfig::GetConfig().LeaseDurationEntry.AddHandler([this, rootSPtr] (EventArgs const&)
    {
        this->UpdateLeaseDuration();
    });
    
    leaseDurationAcrossFDChangeHandler_ = Federation::FederationConfig::GetConfig().LeaseDurationAcrossFaultDomainEntry.AddHandler([this, rootSPtr] (EventArgs const&)
    {
        this->UpdateLeaseDuration();
    });

    unresponsiveDurationChangeHandler_ = Federation::FederationConfig::GetConfig().UnresponsiveDurationEntry.AddHandler([this, rootSPtr](EventArgs const&)
    {
        this->UpdateLeaseDuration();
    });

#if !defined(PLATFORM_UNIX)
    maintenanceIntervalChangeHandler_ = Federation::FederationConfig::GetConfig().LeaseMaintenanceIntervalEntry.AddHandler([this, rootSPtr](EventArgs const&)
    {
        this->UpdateLeaseGlobalConfig();
    });

    delayLeaseAgentCloseIntervalChangeHandler_ = Federation::FederationConfig::GetConfig().DelayLeaseAgentCloseIntervalEntry.AddHandler([this, rootSPtr](EventArgs const&)
    {
        this->UpdateLeaseGlobalConfig();
    });

    this->UpdateLeaseGlobalConfig();
#endif

    appHandle_ = RegisterLeasingApplication(initialSecuritySetting_);

    if (appHandle_ != NULL && SecurityProvider::IsWindowsProvider(leaseSecurity_->SecurityProvider))
    {
        if (!SetSecurityDescriptor())
        {
            auto const winErrorCode = opensf::os::last_error();
            WriteError(TraceSecSettings, "Lease agent could not be opened because SetSecurityDescriptor failed with error code {0}", winErrorCode);
            return Common::ErrorCode::FromWin32Error(winErrorCode);
        }        
    }

    if (appHandle_ == NULL)
    {
        auto const errorCode = opensf::os::last_error();

        if (errorCode == opensf::win32::AccessDenied)
        {
            WriteError(TraceState, "Lease agent {0} register with driver failed with ERROR_ACCESS_DENIED; Check system section in device manager to see if the driver is in working state and you have authorization to access driver.", *this);
        }
        else if (errorCode == opensf::win32::FileNotFound)
        {
            WriteError(TraceState, "Lease agent {0} register with driver failed with error ERROR_FILE_NOT_FOUND; Check system section in device manager to see if the driver is installed.", *this);
        }
        else if (errorCode == opensf::win32::InvalidParameter || errorCode == STATUS_INVALID_PARAMETER)
        {
            WriteError(TraceState, "Lease agent {0} register with driver failed with ERROR_INVALID_PARAMETER; Check configuration for any invalid inputs.", *this);
        }
        else if (errorCode == opensf::win32::RevisionMismatch)
        {
            WriteError(TraceState, "Lease agent {0} register with driver failed with ERROR_REVISION_MISMATCH; Check if the driver is up to date.", *this);
        }

        TESTASSERT_IF(
            errorCode == opensf::win32::InvalidHandle ||
            errorCode == opensf::win32::FileNotFound ||
            errorCode == opensf::win32::AccessDenied ||
            errorCode == opensf::win32::InvalidParameter ||
            errorCode == STATUS_INVALID_PARAMETER ||
            errorCode == STATUS_UNSUCCESSFUL ||
            errorCode == opensf::win32::RevisionMismatch,
            "{0} got invalid return code {1} for registration",
            *this, errorCode);
                   
        WriteWarning(TraceState,
            "Lease agent {0} opened failed: {1}",
            *this, errorCode);

        if (opensf::win32::Retry == errorCode)
            return ErrorCode( ErrorCode::FromWin32Error(errorCode) );
        else
            return ErrorCode( ErrorCodeValue::RegisterWithLeaseDriverFailed );
    }

    pRoot_ = Root.shared_from_this();

    WriteInfo(TraceState,
        "Lease agent {0} opened with handle {1}, instance {2}, config: {3}/{4}/{5}",
        *this, appHandle_, instanceId_,
        LeaseDuration() ,
        LeaseSuspendTimeout(),
        ArbitrationTimeout());
        
    TryStartHeartbeat();

    return ErrorCodeValue::Success;
}

ErrorCode LeaseAgent::OnClose()
{
    Cleanup(false);
    return ErrorCode( ErrorCodeValue::Success );
}

void LeaseAgent::OnAbort()
{
    Cleanup(true);
}

void LeaseAgent::Cleanup(bool isDelayed)
{
    HANDLE oldHandle = opensf::win32::InvalidHandleValue;
    std::wstring id;
    {
        AcquireExclusiveLock lock(leaseAgentLock_);
        id = leaseAgentConfig_.leasingApplicationId_;
        oldHandle = InternalClose();
    }

    if (oldHandle)
    {
        UnregisterLeasingApplication(oldHandle, id, isDelayed);
    }

    StopHeartbeat();

    pRoot_ = nullptr; // Release Reference
}

HANDLE LeaseAgent::InternalClose()
{
    HANDLE oldHandle = appHandle_;

    if (appHandle_ != NULL)
    {
        WriteInfo(TraceState,
            "Closing leases for {0} with handle {1}",
            *this, appHandle_);

        appHandle_ = NULL;
        leaseAgentHandle_ = NULL;

        for (LeasePartnerMap::value_type const & lease : leases_)
        {
            lease.second->Abort();
        }

        leases_.clear();
    }

    if (leaseDurationChangeHandler_)
    {
        Federation::FederationConfig::GetConfig().LeaseDurationEntry.RemoveHandler(leaseDurationChangeHandler_);
        leaseDurationChangeHandler_ = 0;
    }

    if (leaseDurationAcrossFDChangeHandler_)
    {
        Federation::FederationConfig::GetConfig().LeaseDurationAcrossFaultDomainEntry.RemoveHandler(leaseDurationAcrossFDChangeHandler_);
        leaseDurationAcrossFDChangeHandler_ = 0;
    }

    if (unresponsiveDurationChangeHandler_)
    {
        Federation::FederationConfig::GetConfig().UnresponsiveDurationEntry.RemoveHandler(unresponsiveDurationChangeHandler_);
        unresponsiveDurationChangeHandler_ = 0;
    }

#if !defined(PLATFORM_UNIX)
    if (maintenanceIntervalChangeHandler_)
    {
        Federation::FederationConfig::GetConfig().LeaseMaintenanceIntervalEntry.RemoveHandler(maintenanceIntervalChangeHandler_);
        maintenanceIntervalChangeHandler_ = 0;
    }
    if (processAssertExitTimeoutChangeHandler_)
    {
        Federation::FederationConfig::GetConfig().ProcessAssertExitTimeoutEntry.RemoveHandler(processAssertExitTimeoutChangeHandler_);
        processAssertExitTimeoutChangeHandler_ = 0;
    }
    if (delayLeaseAgentCloseIntervalChangeHandler_)
    {
        Federation::FederationConfig::GetConfig().DelayLeaseAgentCloseIntervalEntry.RemoveHandler(delayLeaseAgentCloseIntervalChangeHandler_);
        delayLeaseAgentCloseIntervalChangeHandler_ = 0;
    }
#endif

    return oldHandle;
}

LeasePartner* LeaseAgent::GetLeasePartnerByAddress(std::wstring const & remoteLeaseAddress)
{
    for (auto it = leases_.begin(); it != leases_.end(); ++it)
    {
        if (it->second->GetRemoteLeaseAgentAddress() == remoteLeaseAddress)
        {
            return it->second.get();
        }
    }

    return nullptr;
}

void LeaseAgent::Establish(
    std::wstring const & remoteLeasingApplicationId,
    std::wstring const & remoteFaultDomain,
    std::wstring const & remoteLeaseAddress,
    std::int64_t remoteLeaseAgentInstanceId,
    LEASE_DURATION_TYPE leaseTimeoutType)
{
    // Optimize to avoid actually creating async operation?
    AsyncOperationSPtr context = BeginEstablish(
        remoteLeasingApplicationId,
        remoteFaultDomain,
        remoteLeaseAddress,
        remoteLeaseAgentInstanceId,
        leaseTimeoutType,
        TimeSpan::MaxValue,
        [](AsyncOperationSPtr const & operation) 
    {
        ErrorCode code = LeaseAgent::EndEstablish(operation);
        code.ReadValue();
    },
        nullptr);
}

AsyncOperationSPtr LeaseAgent::BeginEstablish(
    std::wstring const & remoteLeasingApplicationId,
    std::wstring const & remoteFaultDomain,
    std::wstring const &remoteLeaseAgentAddress,
    std::int64_t remoteLeaseAgentInstanceId,
    LEASE_DURATION_TYPE leaseTimeoutType,
    TimeSpan timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & context)

{
    AcquireExclusiveLock lock(leaseAgentLock_);
    if (!appHandle_)
    {
        return AsyncOperation::CreateAndStart<CompletedAsyncOperation>(ErrorCodeValue::OperationFailed, callback, context);
    }

    LeasePartnerSPtr lease;

    auto iter = leases_.find( remoteLeasingApplicationId );
    if (iter == leases_.end())
    {
        lease = std::make_shared<LeasePartner>(*this, appHandle_, leaseAgentConfig_.leasingApplicationId_, remoteLeasingApplicationId, remoteFaultDomain, remoteLeaseAgentAddress, remoteLeaseAgentInstanceId);
        leases_.insert( LeasePartnerMap::value_type( remoteLeasingApplicationId, lease ) );
    }
    else
    {
        lease = iter->second;
    }

    return lease->Establish(leaseTimeoutType, timeout, callback, context );
}

ErrorCode LeaseAgent::EndEstablish(/* [in] */ AsyncOperationSPtr const & operation)
{    
    auto thisPtr = AsyncOperation::End<AsyncOperation>(operation);
    return thisPtr->Error;
}

void LeaseAgent::RetryEstablish( LeasePartnerSPtr const & leaseParnter, LEASE_DURATION_TYPE leaseTimeoutType)
{
    AcquireExclusiveLock lock(leaseAgentLock_);
    if (appHandle_)
    {
        leaseParnter->Retry(leaseTimeoutType);
    }
}

void LeaseAgent::Terminate( std::wstring const & remoteLeasingApplicationId )
{
    AcquireExclusiveLock lock(leaseAgentLock_);
    if (!appHandle_)
    {
        return;
    }

    auto iter = leases_.find( remoteLeasingApplicationId );
    if (iter != leases_.end())
    {
        iter->second->Terminate();
        leases_.erase(iter);
    }
}

bool LeaseAgent::getIsLeaseExpired()
{
    StopwatchTime now = Stopwatch::Now();
    if (now.Ticks < expiryTime_)
    {
        return false;
    }

    // We only need the read lock here, since the write operation has the interlock protected
    AcquireReadLock lock(leaseAgentLock_);
    if (!appHandle_)
    {
        return false;
    }

    std::int32_t milliseconds;
    std::int64_t kernelNow;
    if (!GetLeasingApplicationExpirationTime(milliseconds, kernelNow))
    {
        auto const errorCode = opensf::os::last_error();
        ASSERT_IF( errorCode != opensf::win32::InvalidHandle &&
            errorCode != opensf::win32::InvalidParameter &&
            errorCode != STATUS_INVALID_PARAMETER,
            "{0} got error code {1} from GetLeasingApplicationExpirationTime",
            *this, errorCode );
        return true;
    }

    LeaseAgentEventSource::Events->TTL(
        leaseAgentConfig_.leasingApplicationId_,
        leaseAgentConfig_.localLeaseAddress_,
        static_cast<std::int64_t>(milliseconds));
    
    if (milliseconds == 0)
        return true;
    
    auto const duration = milliseconds == opensf::lease::MaxLong ? LeaseDuration() : TimeSpan::FromMilliseconds(milliseconds);
    auto const newExpiryTime = (now + duration).Ticks;
    auto oldExpiryTime = expiryTime_.load();
    auto initialValue = oldExpiryTime;
    while (!expiryTime_.compare_exchange_strong(initialValue, newExpiryTime))
    {
        // If the current value is greater than me, take the greater value, skip update
        if (newExpiryTime <= initialValue)
        {
            return now.Ticks >= initialValue;
        }

        WriteNoise(TraceReport, "Retrying expiry update {0} = {1} -> {2}", initialValue, oldExpiryTime, newExpiryTime);

        oldExpiryTime = initialValue;
    }

    return now.Ticks >= newExpiryTime;
}

void LeaseAgent::OnLeaseFailed()
{
    ComponentRootSPtr const & root = pRoot_;

    // Notify Leasing Application
    Threadpool::Post(
        [this, root] () mutable { this->leasingApp_.OnLeaseFailed(); });
}

void LeaseAgent::OnRemoteLeasingApplicationFailed( std::wstring const & remoteLeasingApplicationId )
{
    {
        // Find and Erase Lease Partner
        AcquireExclusiveLock lock(leaseAgentLock_);

        WriteInfo(TraceReport,
            "{0} get failure notification for {1}",
            *this, remoteLeasingApplicationId );

        auto iter = leases_.find( remoteLeasingApplicationId );
        if (iter != leases_.end())
        {
            iter->second->Abort();
            leases_.erase(iter);
        }
    }

    // Notify Leasing Application
    ComponentRootSPtr const & root = pRoot_;
    Threadpool::Post(
        [this, root, remoteLeasingApplicationId] { leasingApp_.OnRemoteLeasingApplicationFailed(remoteLeasingApplicationId); });
}

void LeaseAgent::OnLeaseEstablished( std::wstring remoteLeasingApplicationId, HANDLE leaseHandle )
{
    AcquireExclusiveLock lock(leaseAgentLock_);
    auto iter = leases_.find( remoteLeasingApplicationId );
    if (iter != leases_.end())
    {
        iter->second->OnEstablished( leaseHandle );
    }
}

void LeaseAgent::Arbitrate(
    HANDLE appHandle,
    std::int64_t localInstance,
    std::int32_t localTTL,
    std::wstring const & remoteLeaseAddress,
    std::int64_t remoteInstance,
    std::int32_t remoteTTL,
    std::uint16_t remoteVersion,
    std::int64_t monitorLeaseInstance,
    std::int64_t subjectLeaseInstance,
    std::int32_t remoteArbitrationDurationUpperBound)
{
    // TODO: Arbitration Support Methods not implemented.
    if (leaseAgentConfig_.arbitrationEnabled_)
    {
        LeaseAgentInstance local(leaseAgentConfig_.localLeaseAddress_, localInstance);
        LeaseAgentInstance remote(remoteLeaseAddress, remoteInstance);
        {
            AcquireExclusiveLock lock(leaseAgentLock_);
            if (appHandle != appHandle_)
            {
                WriteError(TraceArbitration, "{0} arbitration failed as lease agent has already cleaned up", *this);
                CompleteArbitrationSuccessProcessing(appHandle, localInstance, remoteLeaseAddress.c_str(), remoteInstance, 0, opensf::lease::MaxLong, false);
                return;
            }

            LeasePartner* remotePartner = GetLeasePartnerByAddress(remoteLeaseAddress);
            if (remotePartner)
            {
                remotePartner->OnArbitration();
            }
        }

        ComponentRootSPtr const & root = pRoot_;
        Threadpool::Post(
            [root, this, local, localTTL, remote, remoteTTL, remoteVersion, monitorLeaseInstance, subjectLeaseInstance, remoteArbitrationDurationUpperBound]
            {
                this->leasingApp_.Arbitrate(local, TimeSpan::FromMilliseconds(localTTL), remote, TimeSpan::FromMilliseconds(remoteTTL) + Federation::FederationConfig::GetConfig().LeaseClockUncertaintyInterval, remoteVersion, monitorLeaseInstance, subjectLeaseInstance, remoteArbitrationDurationUpperBound);
            });
    }
    else
    {
        WriteError(TraceArbitration, "{0} arbitration failed as lease agent is not arbitration enabled", *this);
        CompleteArbitrationSuccessProcessing(appHandle, localInstance, remoteLeaseAddress.c_str(), remoteInstance, 0, opensf::lease::MaxLong, false);
    }
}

void LeaseAgent::CompleteArbitrationSuccessProcessing(LONGLONG localInstance, /* [in] */ LPCWSTR remoteLeaseAddress, LONGLONG remoteInstance, TimeSpan localTTL, TimeSpan remoteTTL, BOOL isDelayed)
{
    AcquireExclusiveLock lock(leaseAgentLock_);
    if (!appHandle_)
    {
        return;
    }
    
    std::int32_t localMilliseconds, remoteMilliseconds;
    if (!TryGetLeaseMilliseconds(localTTL, localMilliseconds) ||
        !TryGetLeaseMilliseconds(remoteTTL, remoteMilliseconds) ||
        !CompleteArbitrationSuccessProcessing(appHandle_, localInstance, remoteLeaseAddress, remoteInstance, localMilliseconds, remoteMilliseconds, isDelayed))
    {
        auto const errorCode = opensf::os::last_error();
        ASSERT_IF(errorCode != opensf::win32::InvalidHandle && errorCode != opensf::win32::InvalidParameter,
            "{0} got invalid error code {1} from CompleteArbitrationSuccessProcessing",
            *this, errorCode);

        WriteWarning(TraceArbitration,
            "{0} got error code {1} from CompleteArbitrationSuccessProcessing {2}:{3}-{4}:{5}={6}/{7}",
            *this, errorCode, leaseAgentConfig_.localLeaseAddress_, localInstance, remoteLeaseAddress, remoteInstance, localTTL, remoteTTL);
    }

    if (localTTL == TimeSpan::MaxValue && remoteTTL == TimeSpan::MaxValue)
    {
        LeasePartner* remotePartner = GetLeasePartnerByAddress(remoteLeaseAddress);
        if (remotePartner)
        {
            remotePartner->EstablishAfterArbitration(remoteInstance);
        }
    }
}

#if !defined(PLATFORM_UNIX)
DWORD LeaseAgent::LoadRemoteCertificate(
    DWORD cbCertificate,
    PBYTE pbCertificate,
    PCCERT_CONTEXT *ppCertContext)
{
    HCERTSTORE      hCertStore   = NULL;  
    PCCERT_CONTEXT  pCertContext = NULL;  
    PBYTE           pbCurrentRaw;  
    DWORD           cbCurrentRaw;  
    BOOL            fLeafCert;  
    DWORD           dwError;  

    if (ppCertContext == NULL)  
    {  
        return static_cast<DWORD>(SEC_E_INTERNAL_ERROR);
    }  
  
    if (*ppCertContext != NULL)  
    {  
        CertFreeCertificateContext(*ppCertContext);  
    }  
  
    *ppCertContext = NULL;  

    //
    // Create an in-memory certificate store.
    //

    hCertStore = CertOpenStore(
                    CERT_STORE_PROV_MEMORY,
                    0,
                    0,
                    CERT_STORE_DEFER_CLOSE_UNTIL_LAST_FREE_FLAG,
                    0);

    if (hCertStore == NULL)  
    {
        dwError = opensf::os::last_error();
        WriteWarning(TraceState, "Failed to open in memory cert store : {0}", dwError);
        return dwError;
    }

    fLeafCert    = TRUE;  
    pbCurrentRaw = pbCertificate;
    cbCurrentRaw = cbCertificate;

    do   
    {  
        //
        // Skip to beginning of certificate.
        //
        if (cbCurrentRaw < sizeof(DWORD))  
        {
            dwError = opensf::os::last_error();
            WriteWarning(TraceState, "cbCurrentRaw is less than DWORD");
            goto Cleanup;  
        }  
  
        cbCertificate = *(UNALIGNED DWORD*)pbCurrentRaw;  
  
        pbCurrentRaw += sizeof(DWORD);
        cbCurrentRaw -= sizeof(DWORD);
  
        if (cbCertificate > cbCurrentRaw)  
        {
            dwError = opensf::os::last_error();
            WriteWarning(TraceState, "cbCertificate is greater than cbCurrentRaw");
            goto Cleanup;  
        }  
  
        //
        // Add this certificate to store.
        //
        if (!CertAddEncodedCertificateToStore(  
                hCertStore,   
                X509_ASN_ENCODING,  
                pbCurrentRaw,  
                cbCertificate,  
                CERT_STORE_ADD_USE_EXISTING,  
                &pCertContext))  
        {
            dwError = opensf::os::last_error();
            WriteWarning(TraceState, "Failed to add certificate to store");
            goto Cleanup;  
        }  
  
        pbCurrentRaw += cbCertificate;  
        cbCurrentRaw -= cbCertificate;  
  
        if (fLeafCert)  
        {  
            fLeafCert = FALSE;  
            *ppCertContext = pCertContext;  
        }  
        else  
        {  
            CertFreeCertificateContext(pCertContext);  
        }  
        pCertContext = NULL;  
  
    } while(cbCurrentRaw);  
  
    dwError = ERROR_SUCCESS;  
  
Cleanup:  
  
    CertCloseStore(hCertStore, 0);  
  
    if (dwError != ERROR_SUCCESS)  
    {  
        if(pCertContext)  
        {  
            CertFreeCertificateContext(pCertContext);  
        }  
  
        if(*ppCertContext)  
        {  
            CertFreeCertificateContext(*ppCertContext);  
            *ppCertContext = NULL;  
        }  
    }

    return dwError;
}
#endif

TransportSecuritySPtr LeaseAgent::LeaseSecurity()
{
    AcquireReadLock lockInScope(leaseAgentLock_);
    return leaseSecurity_;
}

#if !defined(PLATFORM_UNIX)
void LeaseAgent::OnCompleteRemoteCertificateVerification(
    DWORD cbCertificate,
    PBYTE pbCertificate,
    PVOID RemoteCertVerifyCallbackOperation)
{
    NTSTATUS verifyResult = STATUS_SUCCESS;

    PCCERT_CONTEXT pCertContext = NULL;
    if (LoadRemoteCertificate(cbCertificate, pbCertificate, &pCertContext))
    {
        WriteWarning(TraceState, "failed to LoadRemoteCertificate, error {0}", opensf::os::last_error());
        return;
    }

    KFinally([=] { ::CertFreeCertificateContext(pCertContext); });

    TransportSecuritySPtr leaseSecuritySPtr = LeaseSecurity();
    verifyResult = SecurityUtil::VerifyCertificate(
        pCertContext,
        leaseSecuritySPtr->Settings().RemoteCertThumbprints(),
        leaseSecuritySPtr->Settings().RemoteX509Names(),
        true,
        leaseSecurity_->Settings().X509CertChainFlags(),
        leaseSecurity_->Settings().ShouldIgnoreCrlOfflineError(false /* this param is ignored for cluster security */));


    if (!SUCCEEDED(verifyResult))
    {
        WriteWarning(TraceState, "Failed SecurityUtil::VerifyCertificate, error {0}", verifyResult);
    }

    ComponentRootSPtr const & root = pRoot_;
    //
    // send the verfiy result back to kernel
    //
    Threadpool::Post(
        [this, root, RemoteCertVerifyCallbackOperation, verifyResult] () { this->CompleteRemoteCertificateVerification(RemoteCertVerifyCallbackOperation, verifyResult); });
}
#endif        

Common::ErrorCode LeaseAgent::SetSecurity(SecuritySettings const & securitySettings)
{
    auto leaseTransportSecurityNew = std::make_shared<TransportSecurity>();
    auto errorCode = leaseTransportSecurityNew->Set(securitySettings);
    if (!errorCode.IsSuccess())
    {
        WriteError(TraceSecSettings, "Invalid security settings: {0}", errorCode);
        return errorCode;
    }

    AcquireWriteLock grab(leaseAgentLock_);
    AcquireWriteLock lockInScope(leaseSecurityLock_);

    errorCode = leaseSecurity_->CanUpgradeTo(*leaseTransportSecurityNew);
    if (!errorCode.IsSuccess())
    {
        WriteError(TraceSecSettings, "CanUpgradeTo failed with error code {0}", errorCode.ErrorCodeValueToString());
        return errorCode;
    }

    leaseSecurity_ = std::move(leaseTransportSecurityNew);
    DWORD winErrorCode;

#ifdef PLATFORM_UNIX
    Invariant(leaseSecurity_->SecurityProvider == SecurityProvider::Ssl);
    if ( !dummyLeaseDriverEnabled_ )
    {
        if(::UpdateSecuritySettings(appHandle_, &(leaseSecurity_->Settings())) == false)
        {
            winErrorCode = opensf::os::last_error();
            WriteError(TraceSecSettings, "Update Certificate failed with error code {0}", winErrorCode);
            return Common::ErrorCode::FromWin32Error(winErrorCode);
        }
    }
#else
    if (leaseSecurity_->SecurityProvider == SecurityProvider::Ssl)
    {
        LeaseCertHashStore origCertHash(certHash_);

        if (!InitializeCertHashStore(securitySettings))
        {
            winErrorCode = opensf::os::last_error();
            WriteError(TraceSecSettings, "InitializeCertHashStore failed with error code {0}", winErrorCode);
            return Common::ErrorCode::FromWin32Error(winErrorCode);
        }


        if (memcmp(certHash_.ShaHash, origCertHash.ShaHash, SHA1_LENGTH) != 0 ||
            memcmp(certHash_.pwszStoreName, origCertHash.pwszStoreName, SCH_CRED_MAX_STORE_NAME_SIZE) != 0)
        {
            if (!UpdateCertificate())
            {
                winErrorCode = opensf::os::last_error();
                WriteError(TraceSecSettings, "Update Certificate failed with error code {0}", winErrorCode);
                return Common::ErrorCode::FromWin32Error(winErrorCode);
            }
        }
    }
    else if (SecurityProvider::IsWindowsProvider(leaseSecurity_->SecurityProvider))
    {
        if (!SetSecurityDescriptor())
        {
            winErrorCode = opensf::os::last_error();
            WriteError(TraceSecSettings, "SetSecurityDescriptor failed with error code {0}", winErrorCode);
            return Common::ErrorCode::FromWin32Error(winErrorCode);
        }        
    }
#endif

    return errorCode;
}

void LeaseAgent::WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
{
    w.Write("{0}@{1}", leaseAgentConfig_.leasingApplicationId_, leaseAgentConfig_.localLeaseAddress_);
}

void LeaseAgent::SetHealthReportCallback(std::function<void(int, std::wstring const &, std::wstring const &)> & callback)
{
    AcquireExclusiveLock lock(*healthReportGlobalLock_);
    healthReportCallback_ = callback;
}

#if !defined(PLATFORM_UNIX)
void LeaseAgent::InvokeHealthReportCallback(int reportCode, LPCWSTR dynamicProperty, LPCWSTR extraDescription)
{
    AcquireReadLock lock(*healthReportGlobalLock_);
    if (healthReportCallback_)
    {
        WriteInfo(TraceState, "Report health reportCode = {0}, dynamicProperty = {1}, extraDescription = {2}", reportCode, dynamicProperty, extraDescription);
        healthReportCallback_(reportCode, dynamicProperty, extraDescription);
    }
}
#endif

