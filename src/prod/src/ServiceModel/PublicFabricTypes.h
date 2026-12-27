#pragma once

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wignored-attributes"
#endif
#if defined(OPENSF_IMPORT_FABRIC_TYPES)
// Parse COM UUIDs before Clang merges SDK imports with legacy Win32 declarations.
#include <Unknwn.h>
#include <wtypes.h>
import opensf.fabrictypes;
#else
#include <FabricTypes.h> // IWYU pragma: export
#endif
#ifdef __clang__
#pragma clang diagnostic pop
#endif
