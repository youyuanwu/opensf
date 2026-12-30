#pragma once

#ifdef OPENSF_IMPORT_STORAGE_OPERATIONS
import opensf.fabricruntime;
#else
#include <FabricRuntime.h>
#endif
#include "Common/ComUnknownBase.h"
#include "OperationTypes.h"
#include <KUnknown.h>
#include "ComOperationData.h"
#include "Partition.h"
