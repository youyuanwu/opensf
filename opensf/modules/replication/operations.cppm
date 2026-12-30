module;

#include <FabricRuntime.h>
#include "Common/ComUnknownBase.h"
#include "Common/ComponentRoot.h"
#include "Common/MoveCPtr.h"
#include "Common/RwLock.h"
#include "Common/Stopwatch.h"
#include "Reliability/Replication/ReplicationPointers.h"
#include "Reliability/Replication/Constants.h"
#include "Reliability/Replication/ComOperation.h"
#include "Reliability/Replication/ComFromBytesOperation.h"

export module opensf.replication.operations;

export namespace Common
{
    using ::Common::ComPointer;
    using ::Common::MoveCPtr;
    using ::Common::make_com;
}

export namespace Reliability::ReplicationComponent
{
    using ::Reliability::ReplicationComponent::ComOperation;
    using ::Reliability::ReplicationComponent::ComFromBytesOperation;
}
