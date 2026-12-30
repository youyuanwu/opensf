module;

#include "Common/HResultValues.h"
#include <rpcndr.h>
#include <wtypes.h>

export module opensf.fabrictypes;

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wignored-attributes"
export extern "C++" {
#include "midl-FabricTypes.h"
}
#pragma clang diagnostic pop

#include "FabricTypes.exports.inc"

export namespace Common
{
    using ::Common::HResultValues;
}

export namespace opensf
{
    inline constexpr FABRIC_INSTANCE_ID invalid_instance_id = FABRIC_INVALID_INSTANCE_ID;
    inline constexpr FABRIC_REPLICA_ID invalid_replica_id = FABRIC_INVALID_REPLICA_ID;
    inline constexpr FABRIC_SEQUENCE_NUMBER invalid_sequence_number = FABRIC_INVALID_SEQUENCE_NUMBER;
}
