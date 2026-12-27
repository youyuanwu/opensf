module;

#include "ServiceModel/PublicFabricTypes.h"

export module opensf.fabrictypes;

// Re-export the SDK declarations, not new module-owned copies of the ABI types.
export using ::FABRIC_ENUMERATION_CONSISTENT_MASK;
export using ::FABRIC_EPOCH;
export using ::FABRIC_ERROR_CODE;
export using ::FABRIC_HEALTH_STATE;
export using ::FABRIC_NETWORK_STATUS;
export using ::FABRIC_NETWORK_TYPE;
export using ::FABRIC_QUERY_SERVICE_STATUS;
export using ::FABRIC_SEQUENCE_NUMBER;
