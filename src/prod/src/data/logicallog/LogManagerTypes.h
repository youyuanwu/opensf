#pragma once

#include <ktl.h>
import opensf.ktl.tasks;
#include "Common/AsyncOperation.h"
#include "Common/TextTraceComponent.h"
#include "ktllogger/KtlLoggerPointers.h"
#include "ktllogger/sys/inc/ktllogger.h"
#include "ILogManagerHandle.h"

namespace Data::Utilities { class PartitionedReplicaId; }
namespace LogTests { class LogicalLogTest; }

#include "data/logicallog/LogManager.h"
