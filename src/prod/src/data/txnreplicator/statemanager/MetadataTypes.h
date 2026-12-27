#pragma once

#include "AllocationTags.h"
#include "data/utilities/FileTypes.h"
#include "data/utilities/LockTypes.h"
#include "../common/ReplicationTypes.h"
#include "StateManager.Public.h"
#include "StateManager.Internal.h"

#include "TracingHeaders.h"

namespace Data
{
    namespace StateManager
    {
        // Lock Context requires
        class MetadataManager;
        class StateManagerTransactionContext;

        // Metadata requires
        class SerializableMetadata;
    }
}

// Enums
#include "StateManagerLockMode.h"
#include "OperationType.h"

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
#include "StateManagerLockContext.h"
#include "StateManagerTransactionContext.h"
#include "StateManagerCopyOperation.h"
#include "Comparer.h"
#include "Helper.h"
