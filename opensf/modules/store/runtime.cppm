module;

#include "Common/ComPointer.h"

export module opensf.store.runtime;
import opensf.storage.operations;

export using ::IFabricOperationDataStream;
export using ::IFabricReplicator;
export using ::IFabricStatefulServicePartition;
export using ::IFabricStateReplicator;

export namespace Common
{
    using ::Common::ComPointer;
}
