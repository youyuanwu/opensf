#pragma once

#include <kstatus.h>
#include "Common/Win32Types.h"

namespace Common
{
    inline constexpr SfStatus K_STATUS_NULL_REF_POINTER = KtlStatusCode(STATUS_SEVERITY_ERROR, FacilityKtl, 39);
    inline constexpr SfStatus K_STATUS_OTHER_SERIALIZATION_ERRORS = KtlStatusCode(STATUS_SEVERITY_ERROR, FacilityKtl, 40);
}
