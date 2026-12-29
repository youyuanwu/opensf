module;

#include "Common/EnumTrace.h"
#include "Common/VariableArgument.h"
#include "data/txnreplicator/common/Epoch.h"
#include "data/txnreplicator/common/BackupVersion.h"

export module opensf.data.versions;

export namespace TxnReplicator
{
    using ::TxnReplicator::Epoch;
    using ::TxnReplicator::BackupVersion;
}
