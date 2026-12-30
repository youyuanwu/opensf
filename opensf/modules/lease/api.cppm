module;

#include <string>
namespace Transport { class SecuritySettings; }
#include "Lease/inc/public/leaselayerpublic.h"

export module opensf.lease.api;
export import opensf.lease.types;
export import opensf.win32.scalars;

export using ::INT;
export using ::PBOOL;
export using ::PULONGLONG;
export using ::PTRANSPORT_LISTEN_ENDPOINT;
export using ::PCTRANSPORT_LISTEN_ENDPOINT;
export using ::PLEASE_CONFIG_DURATIONS;
export using ::LEASE_GLOBAL_CONFIG;
export using ::PLEASE_GLOBAL_CONFIG;
export using ::TRANSPORT_BEHAVIOR_BUFFER;
export using ::PTRANSPORT_BEHAVIOR_BUFFER;

export using ::LEASING_APPLICATION_EXPIRED_CALLBACK;
export using ::LEASING_APPLICATION_LEASE_ESTABLISHED_CALLBACK;
export using ::REMOTE_LEASING_APPLICATION_EXPIRED_CALLBACK;
export using ::LEASING_APPLICATION_ARBITRATE_CALLBACK;
export using ::REMOTE_CERTIFICATE_VERIFY_CALLBACK;
export using ::HEALTH_REPORT_CALLBACK;

export using ::RegisterLeasingApplication;
export using ::UnregisterLeasingApplication;
export using ::EstablishLease;
export using ::TerminateLease;
export using ::GetLeasingApplicationExpirationTime;
export using ::GetRemoteLeaseExpirationTime;
export using ::CompleteArbitrationSuccessProcessing;
export using ::CompleteRemoteCertificateVerification;
export using ::FaultLeaseAgent;
export using ::BlockLeaseAgent;
export using ::SetGlobalLeaseExpirationTime;
export using ::UpdateSecuritySettings;
export using ::SetListenerSecurityDescriptor;
export using ::BlockLeaseConnection;
export using ::ClearTransportBehavior;
export using ::AddTransportBehavior;
export using ::addLeaseBehavior;
export using ::removeLeaseBehavior;
export using ::UpdateLeaseDuration;
export using ::QueryLeaseDuration;
export using ::UpdateHeartbeatResult;
export using ::UpdateLeaseGlobalConfig;

export namespace opensf::lease
{
    inline constexpr auto MaxAddressLength = ENDPOINT_ADDR_CCH_MAX;
    inline constexpr auto MaxAgentIdLength = LEASE_AGENT_ID_CCH_MAX;
    inline constexpr auto TransportAliasLength = TEST_TRANSPORT_ALIAS_LENGTH;
    inline constexpr auto MaxLong = MAXLONG;
}
