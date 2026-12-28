module;

// A bare PAL forward declaration can hide IUnknown's UUID when Clang merges imports.
#include <Unknwn.h>
#include "Common/HResultValues.h"
#include "ServiceModel/PublicFabricTypes.h"

export module opensf.fabrictypes;

#include "FabricTypes.exports.inc"
export using ::LIBID_FabricTypeLib;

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
