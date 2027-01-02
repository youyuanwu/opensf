#pragma once

#include <ktl.h>
import opensf.ktl.tasks;
#include "Common/AsyncOperation.h"
#include "Common/TextTraceComponent.h"
#include "ktllogger/KtlLoggerPointers.h"
import opensf.ktl.logger;
#include "ILogManagerHandle.h"

namespace Data::Utilities { class PartitionedReplicaId; }
namespace LogTests { class LogicalLogTest; }

#include "data/logicallog/LogManager.h"
