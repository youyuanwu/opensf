#pragma once

#include "AllocationTags.h"
#include "Common/EnumTrace.h"
#include "Common/EnumTraceMacros.h"
#include "Common/TextWriter.h"
#include "data/utilities/BinaryTypes.h"
#include "data/utilities/OperationData.h"
#include "data/utilities/PartitionedReplicaTraceComponent.h"
#include "../common/ApplyContext.h"
#include "../common/OperationContext.h"
#include "../common/OperationDataStream.h"
#include "../common/StateProviderInfo.h"

namespace TxnReplicator
{
    struct ITransactionalReplicator;
    class TransactionBase;
}

#include "../common/IStateProvider2.h"
#include "Constants.h"
#include "ApplyType.h"
#include "MetadataMode.h"
#include "SerializationMode.h"

namespace Data
{
    namespace StateManager
    {
        class SerializableMetadata;
    }
}

// Internal
#include "StateProviderInfoInternal.h"
#include "StateProviderIdentifier.h"
#include "OpenParameters.h"
#include "Metadata.h"
#include "StateProviderFilterMode.h"
#include "ActiveStateProviderEnumerator.h"
#include "SerializableMetadata.h"
#include "NamedOperationContext.h"
#include "MetadataOperationData.h"
#include "RedoOperationData.h"
#include "NamedOperationData.h"
#include "CopyNamedOperationData.h"
#include "OperationDataEnumerator.h"
#include "CopyOperationDataStream.h"
#include "NamedOperationDataStream.h"
#include "Comparer.h"
