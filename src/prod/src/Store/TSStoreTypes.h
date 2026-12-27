#pragma once

#include "TSComponentTypes.h"
#include "Common/CompletedAsyncOperation.h"
#include "Common/ComponentRoot.h"
#include "Common/FabricComponent.h"
#include "Common/Guid.h"
#include "Common/TimeSpan.h"
#include "data/data.public.h"

namespace TxnReplicator { class TransactionBase; }
namespace Data::Utilities { using ::_delete; }
namespace Data::TStore { using ::_delete; }

#include "data/utilities/IDisposable.h"
#include "data/utilities/IAsyncEnumerator.h"
#include "data/tstore/StoreTransactionSettings.h"
#include "data/tstore/ReadMode.h"
#include "data/tstore/IStoreTransaction.h"
#include "data/tstore/IDictionaryChangeHandler.h"
#include "data/tstore/IStore.h"
#include "PartitionedReplicaId.h"
#include "PartitionedReplicaTraceComponent.h"
#include "IStoreBase.h"
#include "ReplicatedStoreEnumeratorBase.h"
#include "TSEnumerationBase.h"
