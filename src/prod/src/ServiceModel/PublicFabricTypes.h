#pragma once

#if defined(OPENSF_IMPORT_FABRIC_TYPES)
import opensf.fabrictypes;
#else
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wignored-attributes"
#endif
#include <FabricTypes.h> // IWYU pragma: export
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#endif
