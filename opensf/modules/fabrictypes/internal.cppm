module;

#include <rpcndr.h>
#include <wtypes.h>
#include <FabricTypes.h>

export module opensf.fabrictypes.internal;
export import opensf.fabrictypes;

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wignored-attributes"
export extern "C++" {
#include "midl-FabricTypes_.h"
}
#pragma clang diagnostic pop

#include "FabricTypes_.exports.inc"
