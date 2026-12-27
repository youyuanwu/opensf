module;

#include <FabricTypes.h>
#include "Common/TraceEvent.h"
#include "Common/TraceEventContext.h"
#include "data/txnreplicator/common/Epoch.h"
#include "data/txnreplicator/common/BackupVersion.h"

export module opensf.data.versions;

export namespace TxnReplicator
{
    using ::TxnReplicator::Epoch;
    using ::TxnReplicator::BackupVersion;
}
