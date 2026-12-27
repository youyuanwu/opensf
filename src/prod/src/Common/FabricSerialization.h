#pragma once

#if defined(OPENSF_IMPORT_SERIALIZATION)
#include <ntdef.h>
#include <ntstatus.h>
#include <kstatus.h>
#include <utility>
#include "Common/FabricSerializationMacros.h" // IWYU pragma: export

import opensf.common.serialization;
#else
#include "Common/FabricSerializationHelper.h" // IWYU pragma: export
#endif
