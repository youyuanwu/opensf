module;

#include "Common/ComContracts.h"
import opensf.fabricruntime;
#include "Common/ComUnknownBase.h"
#include "Common/ComponentRoot.h"
#include "Common/MoveCPtr.h"
#include "Common/RwLock.h"
#include "Common/Stopwatch.h"
#include "Reliability/Replication/ReplicationPointers.h"
#include "Reliability/Replication/Constants.h"
#include "Reliability/Replication/ComOperation.h"
#include "Reliability/Replication/ComOperationData.h"
#include "Reliability/Replication/ComFromBytesOperation.h"
#include "Reliability/Replication/ComStartCopyOperation.h"
#include "Reliability/Replication/ComUpdateEpochOperation.h"
#include "Reliability/Replication/ComUserDataOperation.h"

export module opensf.replication.operations;

export namespace opensf
{
    inline constexpr FABRIC_ATOMIC_GROUP_ID invalid_atomic_group_id = FABRIC_INVALID_ATOMIC_GROUP_ID;
}

export namespace Common
{
    using ::Common::ComPointer;
    using ::Common::MoveCPtr;
    using ::Common::make_com;
}

export namespace Reliability::ReplicationComponent
{
    using ::Reliability::ReplicationComponent::ComOperation;
    using ::Reliability::ReplicationComponent::ComOperationData;
    using ::Reliability::ReplicationComponent::ComFromBytesOperation;
    using ::Reliability::ReplicationComponent::ComStartCopyOperation;
    using ::Reliability::ReplicationComponent::ComUpdateEpochOperation;
    using ::Reliability::ReplicationComponent::ComUserDataOperation;
}
