#pragma once

#include <ktl.h>
#include <KTpl.h>
#include <ktrace.h>
#include "Common/Random.h"
#include "Common/Stopwatch.h"
#include "LogManagerTypes.h"
#include "ktllogger/sys/inc/KLogicalLog.h"
#include "data/utilities/PartitionedReplicaTraceComponent.h"

namespace Data::Log { using ::_delete; }
namespace LogTests
{
    class LogTestBase;
    using ::_delete;
    using namespace Data::Log;
}

#include "FileLogicalLog.h"
