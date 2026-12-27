#pragma once

#if defined(OPENSF_IMPORT_FABRIC_TYPES)
#include "ServiceModel/PublicFabricTypes.h"
import opensf.fabrictypes.internal;
#else
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wignored-attributes"
#endif
#include <FabricTypes_.h> // IWYU pragma: export
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#endif
