#pragma once

#include <ktl.h>
#include <KTpl.h>
#include "Common/AsyncOperation.h"
#include "Common/File.h"
#include "Common/TextTraceComponent.h"
#include "ktllogger/KtlLoggerPointers.h"
#include "ktllogger/sys/inc/ktllogger.h"
#include "data/utilities/IDisposable.h"

namespace Data::Utilities { class PartitionedReplicaId; }
namespace LogTests { class LogicalLogTest; }

#include "data/logicallog/KtlLoggerMode.h"
#include "data/logicallog/LogCreationFlags.h"
#include "data/logicallog/ILogicalLogReadStream.h"
#include "data/logicallog/ILogicalLog.h"
#include "data/logicallog/IPhysicalLogHandle.h"
#include "data/logicallog/ILogManagerHandle.h"
#include "data/logicallog/LogManager.h"
