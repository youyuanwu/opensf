module;

#include <FabricRuntime.h>
#include "Common/ComPointer.h"

export module opensf.store.runtime;

export using ::IFabricOperationDataStream;
export using ::IFabricReplicator;
export using ::IFabricStatefulServicePartition;
export using ::IFabricStateReplicator;

export namespace Common
{
    using ::Common::ComPointer;
}
