#pragma once

#include "Hosting2/HostContextTypes.h"
#include "Common/AsyncFabricComponent.h"
#include "Common/Atomics.h"
#include "Common/ComPointer.h"
#include "Common/ComponentRoot.h"
#include "Common/Event.h"
#include "Common/ProcessWait.h"
#include "Common/Types.h"
#include "Transport/IpcTypes.h"
#include "client/ClientPointers.h"
#include "ktllogger/KtlLoggerPointers.h"
#include "data/txnreplicator/TransactionalReplicatorPointers.h"

namespace Common
{
    template <class R> class CommonTimedJobQueue;
    template <class T> class ReaderQueue;
}

#include "Reliability/Failover/FailoverPointers.h"
#include "Reliability/Replication/ReplicationPointers.h"
#include "Hosting2/NodeHostClosedEventArgs.h"
#include "Hosting2/IApplicationHost.h"
#include "Hosting2/ApplicationHost.h"
#include "Hosting2/FabricRuntimeContext.h"
#include "Hosting2/FabricRuntimeImpl.h"
