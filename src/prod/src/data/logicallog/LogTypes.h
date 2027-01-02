#pragma once

#include <ktl.h>
import opensf.ktl.tasks;
#include "Common/Random.h"
#include "Common/Stopwatch.h"
#include "LogManagerTypes.h"
import opensf.ktl.logical_log;
#include "data/utilities/PartitionedReplicaTraceComponent.h"

namespace Data::Log { using ::_delete; }
namespace LogTests
{
    class LogTestBase;
    using ::_delete;
    using namespace Data::Log;
}

#include "FileLogicalLog.h"
