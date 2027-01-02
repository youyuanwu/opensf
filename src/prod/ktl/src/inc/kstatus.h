#pragma once

import opensf.ktl.status;

// Unqualified names for existing SF callers that do not have the SDK macros.
#ifndef STATUS_SUCCESS
#define KTL_STATUS(name, legacy, bits) inline constexpr auto legacy = ktl::status::name;
#include "KtlStatus.def"
#undef KTL_STATUS
#endif

#ifndef STATUS_SEVERITY_WARNING
inline constexpr int STATUS_SEVERITY_WARNING = 2;
inline constexpr int STATUS_SEVERITY_SUCCESS = 0;
inline constexpr int STATUS_SEVERITY_INFORMATIONAL = 1;
inline constexpr int STATUS_SEVERITY_ERROR = 3;
#endif
