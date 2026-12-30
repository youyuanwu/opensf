#pragma once

#include "HealthTypes.h"
#include "QueueTypes.h"
#include "Common/AsyncOperation.h"
#include "Common/Stopwatch.h"
#include "Common/Timer.h"

import opensf.replication.proxies;
import opensf.replication.events;

#include "DecayAverage.h"
#include "ReliableOperationSender.h"
#include "CopySender.h"
#include "CopyAsyncOperation.h"
