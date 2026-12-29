#pragma once

#include "Common/ErrorCode.h"
#include "Common/Global.h"
#include "Common/Guid.h"
#include "Common/LogLevel.h"
#include "Common/RwLock.h"
#include "Common/TraceTaskCodes.h"
#include "Common/VariableArgument.h"
#ifdef OPENSF_STORAGE_CORE
import opensf.data.diagnostics;
#else
#include "Common/TraceEventWriter.h"
#endif
