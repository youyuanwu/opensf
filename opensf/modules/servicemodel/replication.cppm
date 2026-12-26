module;

#include "ServiceModel/InternalFabricTypes.h"
#include <FabricRuntime.h>
#include <FabricRuntime_.h>
#include "Common/ComPointer.h"
#include "Common/ComUnknownBase.h"
#include "Common/ScopedHeap.h"
#include "ServiceModel/transport/SecuritySettings.h"
#include "ServiceModel/reliability/replication/REPointers.h"
#include "ServiceModel/reliability/replication/REConfigMacros.h"
#include "ServiceModel/reliability/replication/ReplicatorSettings.h"
#include "ServiceModel/reliability/replication/ComReplicatorSettingsResult.h"
#include "ServiceModel/data/txnreplicator/TRConfigPointers.h"
#include "ServiceModel/data/txnreplicator/TRConfigMacros.h"
#include "ServiceModel/data/txnreplicator/TransactionalReplicatorSettings.h"
#include "ServiceModel/data/txnreplicator/ComTransactionalReplicatorSettingsResult.h"

export module opensf.servicemodel.replication;

export namespace Reliability::ReplicationComponent
{
    using ::Reliability::ReplicationComponent::ComReplicatorSettingsResult;
    using ::Reliability::ReplicationComponent::ReplicatorSettings;
    using ::Reliability::ReplicationComponent::ReplicatorSettingsUPtr;
}

export namespace TxnReplicator
{
    using ::TxnReplicator::ComTransactionalReplicatorSettingsResult;
    using ::TxnReplicator::TransactionalReplicatorSettings;
    using ::TxnReplicator::TransactionalReplicatorSettingsUPtr;
}
